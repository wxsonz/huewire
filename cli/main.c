/* cli/main.c: the huewire command: --version and dump. Parses arguments
** and prints; every decision is in core or sys. cli/CONTRACT.md */
#include "../core/scheme/scheme.h"
#include "../core/text/text.h"
#include "../sys/library/library.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* room for one scheme's JSON: names and paths escaped at their worst */
# define DUMP_CAP 65536

/* the exit codes of cli/CONTRACT.md */
typedef enum e_code
{
	CODE_DONE = 0,
	CODE_USAGE = 2,
	CODE_NOT_FOUND = 3,
	CODE_BAD_INPUT = 4,
	CODE_INTERNAL = 5,
	CODE_COUNT
}	t_code;

/* what went wrong with a theme, by error: the end of the stderr line */
static const char *const	ERR_WHAT[ERR_COUNT] = {
	"no error",
	"not built",
	"refused: too big, or not a theme name or file",
	"no such theme",
	"out of space",
	"cannot be read"
};

/* what dump was asked for */
typedef struct s_dump_args
{
	const char	*theme;
	t_accent	accent;
}	t_dump_args;

static t_code	code_of_err(t_err err)
{
	switch (err)
	{
		case ERR_OK:
			return (CODE_DONE);
		case ERR_NOT_BUILT:
			return (CODE_INTERNAL);
		case ERR_BAD_INPUT:
			return (CODE_BAD_INPUT);
		case ERR_NOT_FOUND:
			return (CODE_NOT_FOUND);
		case ERR_NO_SPACE:
			return (CODE_INTERNAL);
		case ERR_IO:
			return (CODE_BAD_INPUT);
		case ERR_COUNT:
			return (CODE_INTERNAL);
	}
	assert(0 && "unknown error");
	return (CODE_INTERNAL);
}

/* one line on stderr naming the theme, and the exit code of its error */
static t_code	fail_theme(t_err err, const char *theme)
{
	fprintf(stderr, "huewire: theme '%s': %s\n", theme, ERR_WHAT[err]);
	return (code_of_err(err));
}

/* B3: one line on stderr naming what was wrong, exit 2 */
static t_code	fail_usage(const char *what, const char *name)
{
	fprintf(stderr, "huewire: %s '%s'\n", what, name);
	return (CODE_USAGE);
}

/* B5: stdout must have taken everything written; if not, one line on stderr
** and exit 5 */
static t_code	stdout_done(void)
{
	if (fflush(stdout) != 0 || ferror(stdout))
	{
		fprintf(stderr, "huewire: cannot write to stdout\n");
		return (CODE_INTERNAL);
	}
	return (CODE_DONE);
}

/* B4: the usage text; it depends on nothing in the session */
static t_code	usage(void)
{
	fprintf(stderr, "usage: huewire --version\n");
	fprintf(stderr, "       huewire dump <theme> [--accent NAME]\n");
	return (CODE_USAGE);
}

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
				return (fail_usage("missing value for", "--accent"));
			arg++;
			if (!scheme_accent(argv[arg], &args->accent))
				return (fail_usage("unknown accent", argv[arg]));
		}
		else if (argv[arg][0] == '-')
			return (fail_usage("unknown option", argv[arg]));
		else if (args->theme != NULL)
			return (fail_usage("unexpected argument", argv[arg]));
		else
			args->theme = argv[arg];
	}
	/* 2. the theme is not optional */
	if (args->theme == NULL)
		return (fail_usage("missing argument for", "dump"));
	return (CODE_DONE);
}

/* B2: the theme's scheme as {"single": ...} JSON and a newline on stdout */
static t_code	dump(int argc, char *const *argv)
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
		return (fail_theme(err, args.theme));
	/* 3. derive its roles */
	schemes.count = 1;
	schemes.side[0] = SIDE_SINGLE;
	err = scheme_build(&raw, args.accent, &schemes.scheme[0]);
	if (err != ERR_OK)
		return (fail_theme(err, args.theme));
	/* 4. write the JSON, which must have fit whole, and print it */
	char	buf[DUMP_CAP];
	t_text	out;

	out = text_init(buf, sizeof(buf));
	scheme_json(&schemes, &out);
	if (out.full)
		return (fail_theme(ERR_NO_SPACE, args.theme));
	printf("%s\n", out.data);
	return (stdout_done());
}

int	main(int argc, char **argv)
{
	if (argc < 2)
		return (usage());
	if (strcmp(argv[1], "--version") == 0)
	{
		if (argc > 2)
			return (fail_usage("unexpected argument", argv[2]));
		printf("huewire 0.1.0\n");
		return (stdout_done());
	}
	if (strcmp(argv[1], "dump") == 0)
		return (dump(argc, argv));
	return (fail_usage("unknown command", argv[1]));
}
