/* tests/sys/exec/exec_test.h: shared by the sys/exec tests (not a test).
** Fake tools live in <session>/bin, first in PATH; they only touch files
** in the session (DESK-8). Names errors so a stub fails with "not
** built". */
#ifndef EXEC_TEST_H
# define EXEC_TEST_H

# include "../../lib/hwtest.h"
# include "../../../sys/exec/exec.h"
# include <errno.h>
# include <fcntl.h>
# include <signal.h>
# include <sys/wait.h>
# include <time.h>

# define ET_PATH_LEN 1024

static inline const char	*et_err(t_err e)
{
	static const char	*names[] = {"ERR_OK", "not built (ERR_NOT_BUILT)",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < ERR_COUNT)
		return (names[e]);
	return ("unknown error");
}

/* <session>/<name> */
static inline const char	*et_path(char *buf, const char *name)
{
	snprintf(buf, ET_PATH_LEN, "%.511s/%.500s", g_hw_session, name);
	return (buf);
}

/* a session, with <session>/bin first in PATH and no record set */
static inline void	et_begin(void)
{
	char	bin[ET_PATH_LEN];
	char	path[ET_PATH_LEN + 64];

	hw_session_begin();
	et_path(bin, "bin");
	mkdir(bin, 0755);
	snprintf(path, sizeof(path), "%s:/usr/bin:/bin", bin);
	setenv("PATH", path, 1);
	unsetenv("HUEWIRE_RECORD");
}

/* writes <session>/<name> with body, mode mode */
static inline void	et_write(const char *name, const char *body, mode_t mode)
{
	char	p[ET_PATH_LEN];
	FILE	*f;

	f = fopen(et_path(p, name), "w");
	if (f == NULL || fputs(body, f) < 0 || fclose(f) != 0)
	{
		perror(p);
		exit(2);
	}
	chmod(p, mode);
}

/* a fake tool <session>/bin/<name>: #!/bin/sh then body */
static inline void	et_tool(const char *name, const char *body)
{
	char	rel[ET_PATH_LEN];
	char	all[8192];

	snprintf(rel, sizeof(rel), "bin/%s", name);
	snprintf(all, sizeof(all), "#!/bin/sh\n%s\n", body);
	et_write(rel, all, 0755);
}

/* a tool that appends "ran" to <session>/<mark> and each argument on
** its own line to <session>/<mark>.args */
static inline void	et_marker_tool(const char *name, const char *mark)
{
	char	m[ET_PATH_LEN];
	char	body[4 * ET_PATH_LEN];

	et_path(m, mark);
	snprintf(body, sizeof(body), "echo ran >> '%s'\n"
		"for a in \"$@\"; do printf '%%s\\n' \"$a\"; done > '%s.args'",
		m, m);
	et_tool(name, body);
}

/* the whole file <session>/<name> into buf (NUL-terminated); -1 if it
** can't be read */
static inline long	et_read(const char *name, char *buf, size_t cap)
{
	char	p[ET_PATH_LEN];
	FILE	*f;
	size_t	n;

	f = fopen(et_path(p, name), "rb");
	if (f == NULL)
	{
		buf[0] = '\0';
		return (-1);
	}
	n = fread(buf, 1, cap - 1, f);
	buf[n] = '\0';
	fclose(f);
	return ((long)n);
}

static inline int	et_exists(const char *name)
{
	char		p[ET_PATH_LEN];
	struct stat	st;

	return (lstat(et_path(p, name), &st) == 0);
}

/* checks no child is left, waited or not (no zombie, CONTRACT rules) */
static inline void	et_no_child(const char *what)
{
	char	msg[512];
	pid_t	r;

	r = waitpid(-1, NULL, WNOHANG);
	snprintf(msg, sizeof(msg), "%s: a child is left behind (waitpid "
		"gave %ld)", what, (long)r);
	HW_CHECK(r == -1 && errno == ECHILD, msg);
	while (r > 0)
		r = waitpid(-1, NULL, 0);
}

static inline double	et_now(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((double)ts.tv_sec + (double)ts.tv_nsec / 1e9);
}

/* exec_run(argv); checks the result and *status (status -1: any) */
static inline void	et_run_is(const char *what, const char *const *argv,
	t_err want, int want_status)
{
	char	msg[512];
	int		status;
	t_err	err;

	status = -12345;
	err = exec_run(argv, &status);
	snprintf(msg, sizeof(msg), "%s: got %s, want %s", what, et_err(err),
		et_err(want));
	HW_CHECK(err == want, msg);
	if (want_status >= 0)
	{
		snprintf(msg, sizeof(msg), "%s: got status %d, want %d", what,
			status, want_status);
		HW_CHECK(status == want_status, msg);
	}
}

/* exec_read(argv, out, &status); checks the result and *status */
static inline void	et_read_is(const char *what, const char *const *argv,
	t_text *out, t_err want, int want_status)
{
	char	msg[512];
	int		status;
	t_err	err;

	status = -12345;
	err = exec_read(argv, out, &status);
	snprintf(msg, sizeof(msg), "%s: got %s, want %s", what, et_err(err),
		et_err(want));
	HW_CHECK(err == want, msg);
	if (want_status >= 0)
	{
		snprintf(msg, sizeof(msg), "%s: got status %d, want %d", what,
			status, want_status);
		HW_CHECK(status == want_status, msg);
	}
}

#endif
