/* cli/install/install.c: `huewire install` and `huewire uninstall`: they
** parse and print; every decision is in sys/install.
** cli/install/CONTRACT.md */
#include "../cli.h"
#include "../../core/text/text.h"
#include "../../sys/install/install.h"
#include <stdio.h>
#include <string.h>

/* room for what a run prints: a few lines per app, and its error lines */
# define INSTALL_OUT_CAP 65536
# define INSTALL_ERR_CAP 16384

/* what a line says after its `<app>: `, when huewire changed something */
static const char *const	CHANGED[] = {"added ", "set ", "kept "};

/* B12: does this line of out say something was changed? (`already
** installed` and the `add ... yourself` lines do not) */
static bool	line_changed(const char *line, size_t len)
{
	const char	*what;
	size_t		i;

	what = memchr(line, ':', len);
	if (what == NULL || what + 2 > line + len)
		return (false);
	what += 2;
	for (i = 0; i < sizeof(CHANGED) / sizeof(CHANGED[0]); i++)
	{
		if ((size_t)(line + len - what) >= strlen(CHANGED[i])
			&& strncmp(what, CHANGED[i], strlen(CHANGED[i])) == 0)
			return (true);
	}
	return (false);
}

/* B12: did a line of out say something was changed? */
static bool	out_changed(const t_text *out)
{
	const char	*line;
	const char	*end;

	line = out->data;
	while (line < out->data + out->len)
	{
		end = memchr(line, '\n', out->data + out->len - line);
		if (end == NULL)
			end = out->data + out->len;
		if (line_changed(line, (size_t)(end - line)))
			return (true);
		line = end + 1;
	}
	return (false);
}

/* B12, B13: what the run said: its lines on stdout, its error lines on
** stderr; with say_done and a change, the line that says what to do next.
** CODE_DONE, or the code of what could not be printed */
static t_code	log_print(const t_apply_log *log, bool say_done)
{
	if (log->out.full || log->err.full)
	{
		fprintf(stderr, "huewire: install: too much output\n");
		return (CODE_INTERNAL);
	}
	fputs(log->out.data, stdout);
	fputs(log->err.data, stderr);
	if (say_done && out_changed(&log->out))
		fputs("huewire: installed; run huewire set <theme> to recolour\n",
			stdout);
	return (cli_stdout_done());
}

/* B12, B13: the command's lines and its exit code: a run's error, stdout's,
** and last a tool that was missing or failed (exit 6) */
static t_code	run_command(bool is_install)
{
	t_apply_log	log;
	t_err		err;
	t_code		code;
	char		out_buf[INSTALL_OUT_CAP];
	char		err_buf[INSTALL_ERR_CAP];

	log.out = text_init(out_buf, sizeof(out_buf));
	log.err = text_init(err_buf, sizeof(err_buf));
	log.reload_failed = false;
	err = is_install ? install_run(&log) : uninstall_run(&log);
	code = log_print(&log, is_install && err == ERR_OK);
	if (err != ERR_OK)
	{
		if (code == CODE_DONE && log.err.len == 0)
			fprintf(stderr, "huewire: %s: failed\n",
				is_install ? "install" : "uninstall");
		/* a tool that is not there is told as ERR_NOT_FOUND */
		return (err == ERR_NOT_FOUND ? CODE_RELOAD : cli_code_of_err(err));
	}
	if (code == CODE_DONE && log.reload_failed)
		return (CODE_RELOAD);
	return (code);
}

/* B12, B14: `install`: no arguments */
t_code	cli_install(int argc, char *const *argv)
{
	if (argc > 2)
		return (cli_fail_usage("unexpected argument", argv[2]));
	return (run_command(true));
}

/* B13, B14: `uninstall`: no arguments */
t_code	cli_uninstall(int argc, char *const *argv)
{
	if (argc > 2)
		return (cli_fail_usage("unexpected argument", argv[2]));
	return (run_command(false));
}
