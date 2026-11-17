/* cli/dump.c: `huewire dump <theme> [--accent NAME]`: a theme's scheme as
** JSON on stdout. cli/CONTRACT.md */
#include "cli.h"
#include "../core/scheme/scheme.h"
#include "../core/text/text.h"
#include "../sys/library/library.h"
#include <stdio.h>
#include <string.h>

/* room for one scheme's JSON: names and paths escaped at their worst */
# define DUMP_CAP 65536

/* what dump was asked for */
typedef struct s_dump_args
{
	const char	*theme;
	t_accent	accent;
}	t_dump_args;

/* B3: argv after "dump" into args. CODE_DONE, or CODE_USAGE with its line
** already printed */
static t_code	dump_parse(int argc, char *const *argv, t_dump_args *args)
{
	args->theme = NULL;
	args->accent = ACCENT_BLUE;
	/* 1. every argument: --accent with its value, or the theme */
	int	arg;

	for (arg = 2; arg < argc; arg++)
	{
		if (strcmp(argv[arg], "--accent") == 0)
		{
			if (arg + 1 >= argc)
				return (cli_fail_usage("missing value for", "--accent"));
			arg++;
			if (!scheme_accent(argv[arg], &args->accent))
				return (cli_fail_usage("unknown accent", argv[arg]));
		}
		else if (argv[arg][0] == '-')
			return (cli_fail_usage("unknown option", argv[arg]));
		else if (args->theme != NULL)
			return (cli_fail_usage("unexpected argument", argv[arg]));
		else
			args->theme = argv[arg];
	}
	/* 2. the theme is not optional */
	if (args->theme == NULL)
		return (cli_fail_usage("missing argument for", "dump"));
	return (CODE_DONE);
}

/* B2: the theme's scheme as {"single": ...} JSON and a newline on stdout */
t_code	cli_dump(int argc, char *const *argv)
{
	t_dump_args	args;
	t_raw		raw;
	t_schemes	schemes;
	t_err		err;

	/* 1. the arguments */
	t_code		code;

	code = dump_parse(argc, argv, &args);
	if (code != CODE_DONE)
		return (code);
	/* 2. find, read and parse the theme */
	err = library_load(args.theme, &raw);
	if (err != ERR_OK)
		return (cli_fail_theme(err, args.theme));
	/* 3. derive its roles */
	schemes.count = 1;
	schemes.side[0] = SIDE_SINGLE;
	err = scheme_build(&raw, args.accent, &schemes.scheme[0]);
	if (err != ERR_OK)
		return (cli_fail_theme(err, args.theme));
	/* 4. write the JSON, which must have fit whole, and print it */
	char	buf[DUMP_CAP];
	t_text	out;

	out = text_init(buf, sizeof(buf));
	scheme_json(&schemes, &out);
	if (out.full)
		return (cli_fail_theme(ERR_NO_SPACE, args.theme));
	printf("%s\n", out.data);
	return (cli_stdout_done());
}
