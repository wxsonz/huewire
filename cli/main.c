/* cli/main.c: the huewire command: --version, dump and apply. Parses
** arguments and prints; every decision is in core or sys. cli/CONTRACT.md */
#include "../core/scheme/scheme.h"
#include "../core/text/text.h"
#include "../sys/apply/apply.h"
#include "../sys/library/library.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* room for one scheme's JSON: names and paths escaped at their worst */
# define DUMP_CAP 65536
/* room for what apply prints: a line per file and action, and its errors */
# define APPLY_OUT_CAP 65536
# define APPLY_ERR_CAP 16384

/* the exit codes of cli/CONTRACT.md */
typedef enum e_code
{
	CODE_DONE = 0,
	CODE_USAGE = 2,
	CODE_NOT_FOUND = 3,
	CODE_BAD_INPUT = 4,
	CODE_INTERNAL = 5,
	CODE_RELOAD = 6,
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

/* what apply was asked for: a target, then a theme or a light and a dark */
typedef struct s_apply_args
{
	bool		has_target;
	t_target	target;
	const char	*theme;
	const char	*light;
	const char	*dark;
	t_accent	accent;
}	t_apply_args;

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

/* B7: one line on stderr with a message that names no argument, exit 2 */
static t_code	fail_text(const char *what)
{
	fprintf(stderr, "huewire: %s\n", what);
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
	fprintf(stderr, "       huewire apply --target T (<theme> | --light A"
		" --dark B) [--accent NAME]\n");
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

/* B7: the value of the option at argv[*arg]: the next argument, which *arg
** moves on to. CODE_DONE, or CODE_USAGE with its line already printed */
static t_code	option_value(int argc, char *const *argv, int *arg,
				const char **value)
{
	if (*arg + 1 >= argc)
		return (fail_usage("missing value for", argv[*arg]));
	*arg += 1;
	*value = argv[*arg];
	return (CODE_DONE);
}

/* B7: the argument at argv[*arg] of apply: a theme, or an option with its
** value. CODE_DONE, or CODE_USAGE with its line already printed */
static t_code	apply_arg(int argc, char *const *argv, int *arg,
				t_apply_args *args)
{
	/* 1. a theme: the one argument that is not an option */
	if (argv[*arg][0] != '-')
	{
		if (args->theme != NULL)
			return (fail_usage("unexpected argument", argv[*arg]));
		args->theme = argv[*arg];
		return (CODE_DONE);
	}
	/* 2. the options: each takes the next argument as its value */
	const char	*value;
	t_code		code;

	if (strcmp(argv[*arg], "--target") == 0)
	{
		code = option_value(argc, argv, arg, &value);
		if (code != CODE_DONE)
			return (code);
		if (!apply_target_named(value, &args->target))
			return (fail_usage("unknown target", value));
		args->has_target = true;
		return (CODE_DONE);
	}
	if (strcmp(argv[*arg], "--accent") == 0)
	{
		code = option_value(argc, argv, arg, &value);
		if (code != CODE_DONE)
			return (code);
		if (!scheme_accent(value, &args->accent))
			return (fail_usage("unknown accent", value));
		return (CODE_DONE);
	}
	if (strcmp(argv[*arg], "--light") == 0)
	{
		code = option_value(argc, argv, arg, &value);
		if (code != CODE_DONE)
			return (code);
		args->light = value;
		return (CODE_DONE);
	}
	if (strcmp(argv[*arg], "--dark") == 0)
	{
		code = option_value(argc, argv, arg, &value);
		if (code != CODE_DONE)
			return (code);
		args->dark = value;
		return (CODE_DONE);
	}
	return (fail_usage("unknown option", argv[*arg]));
}

/* B7: argv after "apply" into args. CODE_DONE, or CODE_USAGE with its line
** already printed */
static t_code	apply_parse(int argc, char *const *argv, t_apply_args *args)
{
	args->has_target = false;
	args->theme = NULL;
	args->light = NULL;
	args->dark = NULL;
	args->accent = ACCENT_BLUE;
	/* 1. every argument */
	int		arg;
	t_code	code;

	for (arg = 2; arg < argc; arg++)
	{
		code = apply_arg(argc, argv, &arg, args);
		if (code != CODE_DONE)
			return (code);
	}
	/* 2. a target, then a theme or a light and a dark one, not both */
	if (!args->has_target)
		return (fail_usage("missing argument for", "--target"));
	if (args->theme != NULL && (args->light != NULL || args->dark != NULL))
		return (fail_text("a theme and --light/--dark cannot both be given"));
	if (args->theme == NULL && args->light == NULL && args->dark == NULL)
		return (fail_text("apply needs a theme, or --light and --dark"));
	if (args->theme == NULL && args->light == NULL)
		return (fail_usage("missing argument for", "--light"));
	if (args->theme == NULL && args->dark == NULL)
		return (fail_usage("missing argument for", "--dark"));
	return (CODE_DONE);
}

/* B6: one theme's scheme, put in the next free slot of s as side. Its
** error is named, as for dump */
static t_code	side_add(const char *theme, t_accent accent, t_side side,
				t_schemes *s)
{
	t_raw	raw;
	t_err	err;

	/* 1. find, read and parse the theme */
	err = library_load(theme, &raw);
	if (err != ERR_OK)
		return (fail_theme(err, theme));
	/* 2. derive its roles into the next free slot */
	err = scheme_build(&raw, accent, &s->scheme[s->count]);
	if (err != ERR_OK)
		return (fail_theme(err, theme));
	/* 3. the slot is taken */
	s->side[s->count] = side;
	s->count++;
	return (CODE_DONE);
}

/* B6: the scheme(s) apply renders: one theme, or the light side then the
** dark side, both with the one accent */
static t_code	apply_schemes(const t_apply_args *args, t_schemes *s)
{
	t_code	code;

	s->count = 0;
	if (args->theme != NULL)
		return (side_add(args->theme, args->accent, SIDE_SINGLE, s));
	code = side_add(args->light, args->accent, SIDE_LIGHT, s);
	if (code != CODE_DONE)
		return (code);
	return (side_add(args->dark, args->accent, SIDE_DARK, s));
}

/* B6: renders the scheme(s), writes what changed and reloads. Its lines go
** to stdout, its error line (if any) to stderr */
static t_code	apply(int argc, char *const *argv)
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
	code = apply_schemes(&args, &schemes);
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
	code = stdout_done();
	/* 5. an error is exit 5; a reload that failed is exit 6 (B4) */
	if (err != ERR_OK)
		return (CODE_INTERNAL);
	if (code != CODE_DONE)
		return (code);
	if (result.reload_failed)
		return (CODE_RELOAD);
	return (CODE_DONE);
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
	if (strcmp(argv[1], "apply") == 0)
		return (apply(argc, argv));
	return (fail_usage("unknown command", argv[1]));
}
