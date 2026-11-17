/* cli/choice.c: the choice an argument list names (<theme> | --light A
** --dark B, --accent NAME), for apply, set and preview: one parser, and
** the schemes it builds. cli/CONTRACT.md */
#include "cli.h"
#include "../core/scheme/scheme.h"
#include "../core/text/text.h"
#include "../sys/config/sysconfig.h"
#include "../sys/library/library.h"
#include <stdio.h>
#include <string.h>

/* room for the config's error lines */
# define CONFIG_ERR_CAP 4096

/* B7: the value of the option at argv[*arg]: the next argument, which *arg
** moves on to. CODE_DONE, or CODE_USAGE with its line already printed */
t_code	cli_option_value(int argc, char *const *argv, int *arg,
			const char **value)
{
	if (*arg + 1 >= argc)
		return (cli_fail_usage("missing value for", argv[*arg]));
	*arg += 1;
	*value = argv[*arg];
	return (CODE_DONE);
}

/* B7: the argument at argv[*arg] of a command that takes a choice: a theme,
** or --accent, --light, --dark with its value. CODE_DONE, or CODE_USAGE with
** its line already printed; any other option is unknown */
t_code	cli_pick_arg(int argc, char *const *argv, int *arg, t_pick *pick)
{
	const char	*opt;
	const char	*value;
	t_code		code;

	/* 1. a theme: the one argument that is not an option */
	if (argv[*arg][0] != '-')
	{
		if (pick->theme != NULL)
			return (cli_fail_usage("unexpected argument", argv[*arg]));
		pick->theme = argv[*arg];
		return (CODE_DONE);
	}
	/* 2. the options: each takes the next argument as its value */
	opt = argv[*arg];
	if (strcmp(opt, "--accent") != 0 && strcmp(opt, "--light") != 0
		&& strcmp(opt, "--dark") != 0)
		return (cli_fail_usage("unknown option", opt));
	code = cli_option_value(argc, argv, arg, &value);
	if (code != CODE_DONE)
		return (code);
	if (strcmp(opt, "--light") == 0)
		pick->light = value;
	else if (strcmp(opt, "--dark") == 0)
		pick->dark = value;
	else if (!scheme_accent(value, &pick->accent))
		return (cli_fail_usage("unknown accent", value));
	else
		pick->has_accent = true;
	return (CODE_DONE);
}

/* B7: after the arguments: a theme or a light and a dark one, not both.
** CODE_DONE, or CODE_USAGE with its line already printed */
t_code	cli_pick_check(const t_pick *pick, const char *command)
{
	char	what[64];

	if (pick->theme != NULL && (pick->light != NULL || pick->dark != NULL))
		return (cli_fail_text(
				"a theme and --light/--dark cannot both be given"));
	if (pick->theme == NULL && pick->light == NULL && pick->dark == NULL)
	{
		snprintf(what, sizeof(what),
			"%s needs a theme, or --light and --dark", command);
		return (cli_fail_text(what));
	}
	if (pick->theme == NULL && pick->light == NULL)
		return (cli_fail_usage("missing argument for", "--light"));
	if (pick->theme == NULL && pick->dark == NULL)
		return (cli_fail_usage("missing argument for", "--dark"));
	return (CODE_DONE);
}

/* B8: the accent a command without --accent uses: the config's. A config
** that is refused ends in its own lines on stderr */
t_code	cli_pick_accent(t_pick *pick)
{
	t_config	cfg;
	char		buf[CONFIG_ERR_CAP];
	t_text		err;
	t_err		e;

	if (pick->has_accent)
		return (CODE_DONE);
	err = text_init(buf, sizeof(buf));
	e = config_load(&cfg, &err);
	if (e != ERR_OK)
	{
		if (err.len == 0)
			text_put(&err, "huewire: config: refused\n");
		fputs(err.data, stderr);
		return (cli_code_of_err(e));
	}
	pick->accent = cfg.accent;
	pick->has_accent = true;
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
		return (cli_fail_theme(err, theme));
	/* 2. derive its roles into the next free slot */
	err = scheme_build(&raw, accent, &s->scheme[s->count]);
	if (err != ERR_OK)
		return (cli_fail_theme(err, theme));
	/* 3. the slot is taken */
	s->side[s->count] = side;
	s->count++;
	return (CODE_DONE);
}

/* B6: the scheme(s) of a choice: one theme, or the light side then the
** dark side, both with the one accent */
t_code	cli_pick_schemes(const t_pick *pick, t_schemes *s)
{
	t_code	code;

	s->count = 0;
	if (pick->theme != NULL)
		return (side_add(pick->theme, pick->accent, SIDE_SINGLE, s));
	code = side_add(pick->light, pick->accent, SIDE_LIGHT, s);
	if (code != CODE_DONE)
		return (code);
	return (side_add(pick->dark, pick->accent, SIDE_DARK, s));
}
