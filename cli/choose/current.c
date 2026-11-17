/* cli/current.c: `huewire current [--json]`: the saved choice, as a theme
** name or Ghostty's `light:A,dark:B`, or as JSON. cli/CONTRACT.md */
#include "../cli.h"
#include "../../core/text/text.h"
#include "../../sys/state/state.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* room for two names, each escaped at its worst (six bytes a byte) */
# define CURRENT_CAP 4096

/* B8: the choice as JSON: {"theme":"X"} or {"light":"A","dark":"B"} */
static void	current_json(const t_choice *c, t_text *out)
{
	if (c->count == 1)
	{
		text_put(out, "{\"theme\":");
		text_put_json(out, c->name[0]);
	}
	else
	{
		text_put(out, "{\"light\":");
		text_put_json(out, c->name[0]);
		text_put(out, ",\"dark\":");
		text_put_json(out, c->name[1]);
	}
	text_put(out, "}");
}

/* B8: `current [--json]`: the saved choice on stdout. Nothing saved: exit 3 */
t_code	cli_current(int argc, char *const *argv)
{
	t_choice	c;
	bool		json;
	t_err		err;
	int			arg;

	/* 1. the arguments: only --json */
	json = false;
	for (arg = 2; arg < argc; arg++)
	{
		if (strcmp(argv[arg], "--json") == 0)
			json = true;
		else if (argv[arg][0] == '-')
			return (cli_fail_usage("unknown option", argv[arg]));
		else
			return (cli_fail_usage("unexpected argument", argv[arg]));
	}
	/* 2. the saved choice */
	err = state_load(&c);
	if (err != ERR_OK)
		return (cli_fail_state(err));
	if (c.count == 0)
	{
		fprintf(stderr, "huewire: nothing saved\n");
		return (CODE_NOT_FOUND);
	}
	/* 3. print it: JSON, a theme, or Ghostty's pair */
	char	buf[CURRENT_CAP];
	t_text	out;

	out = text_init(buf, sizeof(buf));
	if (json)
		current_json(&c, &out);
	else if (c.count == 1)
		text_put(&out, c.name[0]);
	else
		text_putf(&out, "light:%s,dark:%s", c.name[0], c.name[1]);
	assert(!out.full);
	printf("%s\n", out.data);
	return (cli_stdout_done());
}
