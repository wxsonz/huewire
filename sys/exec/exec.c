/* sys/exec/exec.c: runs a process, or records its command line when
** HUEWIRE_RECORD names a file. sys/exec/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L
#include "exec.h"
#include "../../core/text/text.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char	**environ;

#define EXEC_LIMIT_MS 10000
#define EXEC_POLL_NS 5000000L
#define EXEC_POLL_MS 5
#define EXEC_SIGNAL_BASE 128
#define EXEC_CHUNK_CAP 4096

/* the record line for argv, newline included, in memory the caller
** frees; NULL when there is no memory. exec_line writes it, so the
** quoting rule lives there only. */
static char	*line_build(const char *const *argv, size_t *len)
{
	char	*line;
	size_t	cap;
	t_text	text;

	/* 1. room for the worst case: every byte a ', and a space after
	** each argument; the last space is the newline, then the NUL */
	size_t	i;

	cap = 0;
	for (i = 0; argv[i] != NULL; i++)
		cap += 4 * strlen(argv[i]) + 3;
	cap += 2;
	line = malloc(cap);
	if (line == NULL)
		return (NULL);
	/* 2. the arguments, then the newline */
	text = text_init(line, cap);
	if (exec_line(argv, &text) != ERR_OK)
	{
		free(line);
		return (NULL);
	}
	text_put(&text, "\n");
	*len = text.len;
	return (line);
}

/* appends len bytes to the file at path, making it if missing */
static t_err	append_all(const char *path, const char *line, size_t len)
{
	int		fd;
	size_t	done;
	ssize_t	n;
	t_err	err;

	fd = open(path, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0644);
	if (fd < 0)
		return (ERR_IO);
	err = ERR_OK;
	done = 0;
	while (done < len && err == ERR_OK)
	{
		n = write(fd, line + done, len - done);
		if (n < 0 && errno == EINTR)
			n = 0;
		if (n < 0)
			err = ERR_IO;
		else
			done += (size_t)n;
	}
	if (close(fd) != 0)
		err = ERR_IO;
	return (err);
}

static t_err	record_run(const char *path, const char *const *argv)
{
	char	*line;
	size_t	len;
	t_err	err;

	len = 0;
	line = line_build(argv, &len);
	if (line == NULL)
		return (ERR_NO_SPACE);
	err = append_all(path, line, len);
	free(line);
	return (err);
}

/* starts argv: stdin from /dev/null, stderr to /dev/null; stdout to
** out_fd when out_fd >= 0, else to /dev/null */
static t_err	spawn_proc(const char *const *argv, int in_fd, int out_fd,
	pid_t *pid)
{
	posix_spawn_file_actions_t	acts;
	int							rc;

	/* 1. the descriptors the child starts with */
	rc = posix_spawn_file_actions_init(&acts);
	if (rc != 0)
		return (ERR_NO_SPACE);
	rc = posix_spawn_file_actions_addopen(&acts, 0, "/dev/null", O_RDONLY, 0);
	if (rc == 0 && in_fd >= 0)
		rc = posix_spawn_file_actions_addclose(&acts, in_fd);
	if (rc == 0)
	{
		if (out_fd >= 0)
		{
			rc = posix_spawn_file_actions_adddup2(&acts, out_fd, 1);
			if (rc == 0 && out_fd != 1)
				rc = posix_spawn_file_actions_addclose(&acts, out_fd);
		}
		else
			rc = posix_spawn_file_actions_addopen(&acts, 1, "/dev/null",
					O_WRONLY, 0);
	}
	if (rc == 0)
		rc = posix_spawn_file_actions_addopen(&acts, 2, "/dev/null",
				O_WRONLY, 0);
	if (rc != 0)
	{
		posix_spawn_file_actions_destroy(&acts);
		return (ERR_NO_SPACE);
	}
	/* 2. start it, looking argv[0] up in PATH */
	rc = posix_spawnp(pid, argv[0], &acts, NULL, (char *const *)argv,
			environ);
	posix_spawn_file_actions_destroy(&acts);
	if (rc == ENOENT)
		return (ERR_NOT_FOUND);
	if (rc != 0)
		return (ERR_IO);
	return (ERR_OK);
}

static int64_t	now_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((int64_t)ts.tv_sec * 1000 + (int64_t)ts.tv_nsec / 1000000);
}

static int	status_of(int raw)
{
	if (WIFEXITED(raw))
		return (WEXITSTATUS(raw));
	return (EXEC_SIGNAL_BASE + WTERMSIG(raw));
}

/* reads available bytes from in_fd into out; past out's room the bytes
** are read and dropped. Sets *closed to true on EOF or read error. */
static void	drain_pipe(int in_fd, t_text *out, bool *closed)
{
	char	buf[EXEC_CHUNK_CAP];
	ssize_t	n;

	while (1)
	{
		n = read(in_fd, buf, sizeof(buf));
		if (n > 0)
		{
			if (out != NULL)
				text_putn(out, buf, (size_t)n);
		}
		else if (n == 0)
		{
			*closed = true;
			break ;
		}
		else
		{
			if (errno == EINTR)
				continue ;
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break ;
			*closed = true;
			break ;
		}
	}
}

/* waits for pid; reads in_fd (when in_fd >= 0) until it closes. Past the
** limit the process is killed (ERR_IO). Either way pid is waited for,
** so no zombie is left. */
static t_err	wait_proc(pid_t pid, int in_fd, t_text *out, int *status)
{
	int		raw;
	pid_t	got;
	bool	child_done;
	bool	pipe_done;

	/* 1. poll until child ends and pipe closes, or limit passes */
	int64_t			start;
	struct pollfd	pfd;
	struct timespec	nap;

	child_done = false;
	pipe_done = (in_fd < 0);
	nap.tv_sec = 0;
	nap.tv_nsec = EXEC_POLL_NS;
	start = now_ms();
	while (now_ms() - start < EXEC_LIMIT_MS)
	{
		if (!child_done)
		{
			got = waitpid(pid, &raw, WNOHANG);
			if (got == pid)
				child_done = true;
			else if (got < 0 && errno != EINTR)
			{
				if (in_fd >= 0)
					close(in_fd);
				return (ERR_IO);
			}
		}
		if (!pipe_done)
		{
			drain_pipe(in_fd, out, &pipe_done);
			if (pipe_done)
			{
				close(in_fd);
				in_fd = -1;
			}
		}
		if (child_done && pipe_done)
		{
			*status = status_of(raw);
			return (ERR_OK);
		}
		if (in_fd >= 0)
		{
			pfd.fd = in_fd;
			pfd.events = POLLIN;
			pfd.revents = 0;
			poll(&pfd, 1, EXEC_POLL_MS);
		}
		else
			nanosleep(&nap, NULL);
	}
	/* 2. still running or pipe open: kill it and collect it */
	if (in_fd >= 0)
		close(in_fd);
	if (!child_done)
	{
		kill(pid, SIGKILL);
		got = waitpid(pid, &raw, 0);
		while (got < 0 && errno == EINTR)
			got = waitpid(pid, &raw, 0);
		if (got == pid)
			*status = status_of(raw);
	}
	else
		*status = EXEC_SIGNAL_BASE + 9;
	return (ERR_IO);
}

/* starts argv and waits for it; stdout goes to out (when out != NULL)
** or to /dev/null */
static t_err	exec_proc(const char *const *argv, t_text *out, int *status)
{
	*status = 0;
	/* 1. nothing to run without a command */
	if (argv == NULL || argv[0] == NULL)
		return (ERR_BAD_INPUT);
	/* 2. recording: write the line and run nothing */
	const char	*record;

	record = getenv("HUEWIRE_RECORD");
	if (record != NULL && record[0] != '\0')
		return (record_run(record, argv));
	/* 3. run it and wait */
	int		pfd[2];
	int		in_fd;
	int		out_fd;
	pid_t	pid;
	t_err	err;

	in_fd = -1;
	out_fd = -1;
	if (out != NULL)
	{
		if (pipe(pfd) != 0)
			return (ERR_IO);
		fcntl(pfd[0], F_SETFD, FD_CLOEXEC);
		fcntl(pfd[0], F_SETFL, O_NONBLOCK);
		fcntl(pfd[1], F_SETFD, FD_CLOEXEC);
		in_fd = pfd[0];
		out_fd = pfd[1];
	}
	err = spawn_proc(argv, in_fd, out_fd, &pid);
	if (out_fd >= 0)
		close(out_fd);
	if (err != ERR_OK)
	{
		if (in_fd >= 0)
			close(in_fd);
		return (err);
	}
	return (wait_proc(pid, in_fd, out, status));
}

t_err	exec_run(const char *const *argv, int *status)
{
	return (exec_proc(argv, NULL, status));
}

t_err	exec_read(const char *const *argv, t_text *out, int *status)
{
	return (exec_proc(argv, out, status));
}
