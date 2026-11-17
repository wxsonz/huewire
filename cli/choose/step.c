/* cli/choose/step.c: `next` and `prev`: the saved theme's neighbour in
** browse order (sys/browse), then as `set`. cli/CONTRACT.md B10 */
#include "../cli.h"
#include "../../sys/browse/browse.h"
#include "../../sys/state/state.h"
#include <stdio.h>

/* B10: `next` and `prev`: the saved theme's neighbour in browse order,
** then as `set` */
static t_code	step_command(int argc, char *const *argv, int step)
{
	t_choice	saved;
	t_pick		pick;
	t_browse	b;
	t_err		err;
	t_code		code;

	/* 1. no arguments */
	if (argc > 2)
		return (cli_fail_usage(argv[2][0] == '-' ? "unknown option"
				: "unexpected argument", argv[2]));
	/* 2. the saved choice; a pair cannot step */
	err = state_load(&saved);
	if (err != ERR_OK)
		return (cli_fail_state(err));
	if (saved.count == 2)
		return (cli_fail_text("the saved choice is a pair: next and prev "
				"need one theme"));
	/* 3. the browse list, using the config's accent */
	pick = (t_pick){NULL, NULL, NULL, false, ACCENT_BLUE};
	code = cli_pick_accent(&pick);
	if (code != CODE_DONE)
		return (code);
	err = browse_build(pick.accent, &b);
	if (err != ERR_OK)
	{
		fprintf(stderr, "huewire: cannot list the themes\n");
		return (cli_code_of_err(err));
	}
	/* 4. step in the list (empty: exit 3), then set */
	uint32_t	to;

	if (b.count == 0)
	{
		fprintf(stderr, "huewire: no themes\n");
		browse_free(&b);
		return (CODE_NOT_FOUND);
	}
	to = browse_step(&b, saved.count == 1 ? saved.name[0] : NULL, step);
	pick.theme = b.entry[to].item.name;
	code = cli_set_pick(&pick);
	browse_free(&b);
	return (code);
}

t_code	cli_next(int argc, char *const *argv)
{
	return (step_command(argc, argv, 1));
}

t_code	cli_prev(int argc, char *const *argv)
{
	return (step_command(argc, argv, -1));
}
