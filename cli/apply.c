/* cli/apply.c: `huewire apply --target T <choice>`: one target rendered,
** written and reloaded. cli/CONTRACT.md */
#include "cli.h"
#include "../core/text/text.h"
#include "../sys/apply/apply.h"
#include <stdio.h>
#include <string.h>

/* room for what apply prints: a line per file and action, and its errors */
# define APPLY_OUT_CAP 65536
# define APPLY_ERR_CAP 16384

/* what apply was asked for: a target, then a choice */
typedef struct s_apply_args
{
	bool		has_target;
	t_target	target;
	t_pick		pick;
}	t_apply_args;

/* B7: argv after "apply" into args. CODE_DONE, or CODE_USAGE with its line
** already printed */
static t_code	apply_parse(int argc, char *const *argv, t_apply_args *args)
{
	args->has_target = false;
	args->pick = (t_pick){NULL, NULL, NULL, false, ACCENT_BLUE};
	/* 1. every argument: --target with its value, or part of the choice */
	int			arg;
	const char	*value;
	t_code		code;

	for (arg = 2; arg < argc; arg++)
	{
		if (strcmp(argv[arg], "--target") != 0)
			code = cli_pick_arg(argc, argv, &arg, &args->pick);
		else
		{
			code = cli_option_value(argc, argv, &arg, &value);
			if (code == CODE_DONE && !apply_target_named(value, &args->target))
				return (cli_fail_usage("unknown target", value));
			args->has_target = true;
		}
		if (code != CODE_DONE)
			return (code);
	}
	/* 2. a target, then the choice */
	if (!args->has_target)
		return (cli_fail_usage("missing argument for", "--target"));
	return (cli_pick_check(&args->pick, "apply"));
}

/* B6: renders the scheme(s), writes what changed and reloads. Its lines go
** to stdout, its error line (if any) to stderr */
t_code	cli_apply(int argc, char *const *argv)
{
	t_apply_args	args;
	t_schemes		schemes;
	t_apply_log		result;
	t_err			err;
	t_code			code;

	/* 1. the arguments */
	code = apply_parse(argc, argv, &args);
	if (code != CODE_DONE)
		return (code);
	/* 2. build the scheme(s) */
	code = cli_pick_schemes(&args.pick, &schemes);
	if (code != CODE_DONE)
		return (code);
	/* 3. render, write what changed, reload; the text goes in our buffers */
	char	out_buf[APPLY_OUT_CAP];
	char	err_buf[APPLY_ERR_CAP];

	result.out = text_init(out_buf, sizeof(out_buf));
	result.err = text_init(err_buf, sizeof(err_buf));
	result.reload_failed = false;
	err = apply_run(args.target, &schemes, &result);
	/* 4. what the run said: its lines on stdout, its error line on stderr */
	if (result.out.full || result.err.full)
	{
		fprintf(stderr, "huewire: apply: too much output\n");
		return (CODE_INTERNAL);
	}
	fputs(result.out.data, stdout);
	fputs(result.err.data, stderr);
	code = cli_stdout_done();
	/* 5. an error is exit 5; a reload that failed is exit 6 (B4) */
	if (err != ERR_OK)
		return (CODE_INTERNAL);
	if (code != CODE_DONE)
		return (code);
	if (result.reload_failed)
		return (CODE_RELOAD);
	return (CODE_DONE);
}
