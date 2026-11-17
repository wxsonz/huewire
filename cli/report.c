/* cli/report.c: the command's error lines on stderr and its exit codes:
** the only place that turns an error into text. cli/CONTRACT.md */
#include "cli.h"
#include <assert.h>
#include <stdio.h>

/* what went wrong with a theme, by error: the end of the stderr line */
static const char *const	ERR_WHAT[ERR_COUNT] = {
	"no error",
	"not built",
	"refused: too big, or not a theme name or file",
	"no such theme",
	"out of space",
	"cannot be read"
};

/* the exit code of each error (cli/CONTRACT.md) */
static const t_code	CODE_OF_ERR[ERR_COUNT] = {
	[ERR_OK] = CODE_DONE,
	[ERR_NOT_BUILT] = CODE_INTERNAL,
	[ERR_BAD_INPUT] = CODE_BAD_INPUT,
	[ERR_NOT_FOUND] = CODE_NOT_FOUND,
	[ERR_NO_SPACE] = CODE_INTERNAL,
	[ERR_IO] = CODE_BAD_INPUT
};

t_code	cli_code_of_err(t_err err)
{
	assert(err < ERR_COUNT);
	return (CODE_OF_ERR[err]);
}

/* one line on stderr naming the theme, and the exit code of its error */
t_code	cli_fail_theme(t_err err, const char *theme)
{
	fprintf(stderr, "huewire: theme '%s': %s\n", theme, ERR_WHAT[err]);
	return (cli_code_of_err(err));
}

/* B3: one line on stderr naming what was wrong, exit 2 */
t_code	cli_fail_usage(const char *what, const char *name)
{
	fprintf(stderr, "huewire: %s '%s'\n", what, name);
	return (CODE_USAGE);
}

/* B7: one line on stderr with a message that names no argument, exit 2 */
t_code	cli_fail_text(const char *what)
{
	fprintf(stderr, "huewire: %s\n", what);
	return (CODE_USAGE);
}

/* B8: one line on stderr for a state file that failed; a file that is bad
** is exit 4, any other error exit 5 (a missing state is not an error here) */
t_code	cli_fail_state(t_err err)
{
	fprintf(stderr, "huewire: state: refused, unreadable or unwritable\n");
	if (err == ERR_BAD_INPUT || err == ERR_IO)
		return (CODE_BAD_INPUT);
	return (CODE_INTERNAL);
}

/* B5: stdout must have taken everything written; if not, one line on stderr
** and exit 5 */
t_code	cli_stdout_done(void)
{
	if (fflush(stdout) != 0 || ferror(stdout))
	{
		fprintf(stderr, "huewire: cannot write to stdout\n");
		return (CODE_INTERNAL);
	}
	return (CODE_DONE);
}
