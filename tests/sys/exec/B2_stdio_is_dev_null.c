/* B2: the process gets stdin from /dev/null and its stdout and stderr go
** to /dev/null (nothing reaches the caller's). sys/exec/CONTRACT.md */
#include "exec_test.h"

int	main(void)
{
	char	p[ET_PATH_LEN];
	char	body[4 * ET_PATH_LEN];
	char	got[4096];
	char	msg[5000];
	int		fd[2];
	int		out;
	int		keep[2];
	int		status;
	t_err	err;

	et_begin();
	snprintf(body, sizeof(body),
		"i=$(readlink /proc/$$/fd/0); o=$(readlink /proc/$$/fd/1)\n"
		"e=$(readlink /proc/$$/fd/2)\n"
		"printf '%%s\\n' \"$i\" \"$o\" \"$e\" > '%s'\n"
		"cat > '%s.in'\necho to-stdout\necho to-stderr >&2",
		et_path(p, "fds"), p);
	et_tool("hwio", body);
	/* the caller's stdin is a pipe holding text; its stdout and stderr a
	** file: a process that inherits them would show it */
	if (pipe(fd) != 0 || write(fd[1], "LEAK\n", 5) != 5)
		return (2);
	close(fd[1]);
	dup2(fd[0], 0);
	close(fd[0]);
	out = open(et_path(p, "caller-out"), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (out < 0)
		return (2);
	fflush(stdout);
	fflush(stderr);
	keep[0] = dup(1);
	keep[1] = dup(2);
	dup2(out, 1);
	dup2(out, 2);
	close(out);
	status = -1;
	err = exec_run((const char *[]){"hwio", NULL}, &status);
	dup2(keep[0], 1);
	dup2(keep[1], 2);
	snprintf(msg, sizeof(msg), "got %s status %d, want ERR_OK status 0",
		et_err(err), status);
	HW_CHECK(err == ERR_OK && status == 0, msg);
	et_read("fds", got, sizeof(got));
	snprintf(msg, sizeof(msg), "fds 0 1 2 are [%s], want /dev/null each",
		got);
	HW_CHECK(strcmp(got, "/dev/null\n/dev/null\n/dev/null\n") == 0, msg);
	HW_CHECK(et_read("fds.in", got, sizeof(got)) == 0,
		"the process read the caller's stdin");
	HW_CHECK(et_read("caller-out", got, sizeof(got)) <= 0,
		"the process wrote to the caller's stdout or stderr");
	et_no_child("stdio");
	return (hw_done());
}
