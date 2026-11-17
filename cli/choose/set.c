/* cli/set.c: `set`, `preview` and `revert`: one choice onto every configured
** target. set and revert then keep it as the saved choice; preview never
** does. cli/CONTRACT.md */
#include "../cli.h"
#include "../../core/text/text.h"
#include "../../sys/recolour/recolour.h"
#include "../../sys/state/state.h"
#include <stdio.h>
#include <string.h>

/* room for what a recolour prints: a line per file and action of every
** target, and its error lines */
# define RECOLOUR_OUT_CAP 262144
# define RECOLOUR_ERR_CAP 16384

/* the names of --tier, one row each */
static const struct
{
	const char	*name;
	t_tier		tier;
}	TIERS[] = {
	{"live", TIER_LIVE},
	{"settled", TIER_SETTLED},
	{"all", TIER_ALL}
};

/* what set or preview was asked for */
typedef struct s_set_args
{
	t_pick	pick;
	t_tier	tier;
}	t_set_args;

/* B9: the tier a --tier value names */
static bool	tier_named(const char *name, t_tier *tier)
{
	size_t	i;

	for (i = 0; i < sizeof(TIERS) / sizeof(TIERS[0]); i++)
	{
		if (strcmp(name, TIERS[i].name) == 0)
		{
			*tier = TIERS[i].tier;
			return (true);
		}
	}
	return (false);
}

/* B8: argv after "set" or "preview" into args; only preview takes --tier.
** CODE_DONE, or CODE_USAGE with its line already printed */
static t_code	set_parse(int argc, char *const *argv, bool is_preview,
					t_set_args *args)
{
	args->pick = (t_pick){NULL, NULL, NULL, false, ACCENT_BLUE};
	args->tier = is_preview ? TIER_LIVE : TIER_ALL;
	/* 1. every argument: --tier with its value, or part of the choice */
	int			arg;
	const char	*value;
	t_code		code;

	for (arg = 2; arg < argc; arg++)
	{
		if (!is_preview || strcmp(argv[arg], "--tier") != 0)
			code = cli_pick_arg(argc, argv, &arg, &args->pick);
		else
		{
			code = cli_option_value(argc, argv, &arg, &value);
			if (code == CODE_DONE && !tier_named(value, &args->tier))
				return (cli_fail_usage("unknown tier", value));
		}
		if (code != CODE_DONE)
			return (code);
	}
	/* 2. the choice */
	return (cli_pick_check(&args->pick, argv[1]));
}

/* B8: the pick as the choice sys/state keeps. ERR_BAD_INPUT when a name is
** too long to keep (a theme given as a long path) */
static t_err	choice_of_pick(const t_pick *pick, t_choice *c)
{
	const char	*name[2];
	uint32_t	i;

	name[0] = pick->theme != NULL ? pick->theme : pick->light;
	name[1] = pick->dark;
	c->count = pick->theme != NULL ? 1 : 2;
	for (i = 0; i < c->count; i++)
	{
		if (strlen(name[i]) >= NAME_MAX_LEN)
			return (ERR_BAD_INPUT);
		strcpy(c->name[i], name[i]);
	}
	return (ERR_OK);
}

/* B8: what the run said: its lines on stdout, its error line on stderr.
** CODE_DONE, or the code of what could not be printed */
static t_code	log_print(const t_apply_log *log)
{
	if (log->out.full || log->err.full)
	{
		fprintf(stderr, "huewire: recolour: too much output\n");
		return (CODE_INTERNAL);
	}
	fputs(log->out.data, stdout);
	fputs(log->err.data, stderr);
	return (cli_stdout_done());
}

/* B8, B9: the choice onto every configured target, up to tier; then, with
** keep and when that returned ERR_OK (a failed reload too), saved */
static t_code	set_run(const t_pick *choice, t_tier tier, bool keep)
{
	t_pick		pick;
	t_schemes	schemes;
	t_apply_log	log;
	t_choice	saved;
	t_err		err;
	t_err		kept;
	t_code		code;

	/* 1. the accent: --accent, else the config's; then the schemes */
	pick = *choice;
	code = cli_pick_accent(&pick);
	if (code == CODE_DONE)
		code = cli_pick_schemes(&pick, &schemes);
	if (code != CODE_DONE)
		return (code);
	/* 2. recolour; the text goes in our buffers */
	char	out_buf[RECOLOUR_OUT_CAP];
	char	err_buf[RECOLOUR_ERR_CAP];

	log.out = text_init(out_buf, sizeof(out_buf));
	log.err = text_init(err_buf, sizeof(err_buf));
	log.reload_failed = false;
	err = recolour_run(tier, &schemes, &log);
	/* 3. keep the choice, when asked to and nothing failed but a reload */
	kept = ERR_OK;
	if (keep && err == ERR_OK)
	{
		kept = choice_of_pick(&pick, &saved);
		if (kept == ERR_OK)
			kept = state_save(&saved);
	}
	/* 4. say it, then the exit code: a run's error, the state's, stdout's,
	** and last a reload that failed (exit 6) */
	code = log_print(&log);
	if (err != ERR_OK)
		return (cli_code_of_err(err));
	if (kept != ERR_OK)
		return (cli_fail_state(kept));
	if (code == CODE_DONE && log.reload_failed)
		return (CODE_RELOAD);
	return (code);
}

/* B8, B9: `set <choice>` (every target, then the choice is kept) or
** `preview <choice> [--tier T]` (live by default, never kept) */
static t_code	set_command(int argc, char *const *argv, bool is_preview)
{
	t_set_args	args;
	t_code		code;

	code = set_parse(argc, argv, is_preview, &args);
	if (code != CODE_DONE)
		return (code);
	return (set_run(&args.pick, args.tier, !is_preview));
}

t_code	cli_set(int argc, char *const *argv)
{
	return (set_command(argc, argv, false));
}

t_code	cli_preview(int argc, char *const *argv)
{
	return (set_command(argc, argv, true));
}

/* B9: `revert`: the kept choice, as set. Nothing kept: exit 3 */
t_code	cli_revert(int argc, char *const *argv)
{
	t_choice	saved;
	t_pick		pick;
	t_err		err;

	/* 1. no arguments */
	if (argc > 2)
		return (cli_fail_usage("unexpected argument", argv[2]));
	/* 2. the kept choice */
	err = state_load(&saved);
	if (err != ERR_OK)
		return (cli_fail_state(err));
	if (saved.count == 0)
	{
		fprintf(stderr, "huewire: nothing saved\n");
		return (CODE_NOT_FOUND);
	}
	/* 3. as set */
	pick = (t_pick){NULL, NULL, NULL, false, ACCENT_BLUE};
	if (saved.count == 1)
		pick.theme = saved.name[0];
	else
	{
		pick.light = saved.name[0];
		pick.dark = saved.name[1];
	}
	return (set_run(&pick, TIER_ALL, true));
}

/* `set` for a choice already made: next and prev use it (B10) */
t_code	cli_set_pick(const t_pick *pick)
{
	return (set_run(pick, TIER_ALL, true));
}
