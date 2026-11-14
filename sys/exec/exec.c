/* sys/exec/exec.c: runs a process, or records its command line when
** HUEWIRE_RECORD names a file. sys/exec/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L
#include "exec.h"
#include <errno.h>
#include <fcntl.h>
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
#define EXEC_SIGNAL_BASE 128

/* besides A-Za-z0-9, the bytes an argument may hold without quotes */
static const char	SAFE_PUNCT[] = "_-./=:,@%+";

static bool	char_is_safe(char c)
{
	if (c >= 'A' && c <= 'Z')
		return (true);
	if (c >= 'a' && c <= 'z')
		return (true);
	if (c >= '0' && c <= '9')
		return (true);
	return (c != '\0' && strchr(SAFE_PUNCT, c) != NULL);
}

/* an empty argument is not safe: it must be written as '' */
static bool	arg_is_safe(const char *arg)
{
	size_t	i;

	if (arg[0] == '\0')
		return (false);
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (!char_is_safe(arg[i]))
			return (false);
	}
	return (true);
}

/* writes arg as sh needs it into out; returns the bytes written */
static size_t	arg_put(char *out, const char *arg)
{
	size_t	len;
	size_t	i;

	if (arg_is_safe(arg))
	{
		len = strlen(arg);
		memcpy(out, arg, len);
		return (len);
	}
	out[0] = '\'';
	len = 1;
	for (i = 0; arg[i] != '\0'; i++)
	{
		if (arg[i] == '\'')
		{
			memcpy(out + len, "'\\''", 4);
			len += 4;
		}
		else
		{
			out[len] = arg[i];
			len++;
		}
	}
	out[len] = '\'';
	len++;
	return (len);
}

/* the record line for argv, newline included, in memory the caller
** frees; NULL when there is no memory */
static char	*line_build(const char *const *argv, size_t *len)
{
	char	*line;
	size_t	cap;
	size_t	used;
	size_t	i;

	/* 1. room for the worst case: every byte a ', and a space after
	** each argument; the last space is the newline */
	cap = 0;
	for (i = 0; argv[i] != NULL; i++)
		cap += 4 * strlen(argv[i]) + 3;
	line = malloc(cap + 1);
	if (line == NULL)
		return (NULL);
	/* 2. the arguments, one space between them, then the newline */
	used = 0;
	for (i = 0; argv[i] != NULL; i++)
	{
		if (i > 0)
		{
			line[used] = ' ';
			used++;
		}
		used += arg_put(line + used, argv[i]);
	}
	line[used] = '\n';
	used++;
	*len = used;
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

/* starts argv with stdin from /dev/null, stdout and stderr to it */
static t_err	spawn_quiet(const char *const *argv, pid_t *pid)
{
	posix_spawn_file_actions_t	acts;
	int							rc;

	/* 1. the three descriptors the process starts with */
	int		fd;
	int		flags;

	rc = posix_spawn_file_actions_init(&acts);
	if (rc != 0)
		return (ERR_NO_SPACE);
	for (fd = 0; fd < 3 && rc == 0; fd++)
	{
		flags = O_WRONLY;
		if (fd == 0)
			flags = O_RDONLY;
		rc = posix_spawn_file_actions_addopen(&acts, fd, "/dev/null",
				flags, 0);
	}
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

/* waits for pid; past the limit it is killed (ERR_IO). Either way pid
** is waited for, so no zombie is left. */
static t_err	wait_limit(pid_t pid, int *status)
{
	int		raw;
	pid_t	got;

	/* 1. poll until it ends or the limit passes */
	int64_t			start;
	struct timespec	nap;

	nap.tv_sec = 0;
	nap.tv_nsec = EXEC_POLL_NS;
	start = now_ms();
	while (now_ms() - start < EXEC_LIMIT_MS)
	{
		got = waitpid(pid, &raw, WNOHANG);
		if (got == pid)
		{
			*status = status_of(raw);
			return (ERR_OK);
		}
		if (got < 0 && errno != EINTR)
			return (ERR_IO);
		nanosleep(&nap, NULL);
	}
	/* 2. still running: kill it and collect it */
	kill(pid, SIGKILL);
	got = waitpid(pid, &raw, 0);
	while (got < 0 && errno == EINTR)
		got = waitpid(pid, &raw, 0);
	if (got == pid)
		*status = status_of(raw);
	return (ERR_IO);
}

t_err	exec_run(const char *const *argv, int *status)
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
	pid_t	pid;
	t_err	err;

	err = spawn_quiet(argv, &pid);
	if (err != ERR_OK)
		return (err);
	return (wait_limit(pid, status));
}
