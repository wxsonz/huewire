/* cli/list/list.c: `list [--json] [--all]`: every theme in browse order
** (sys/browse), one name per line or one JSON array. cli/list/CONTRACT.md */
#include "../cli.h"
#include "../../core/catalog/catalog.h"
#include "../../core/text/text.h"
#include "../../sys/browse/browse.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* room for one JSON entry: a name escaped at its worst, and the colours */
#define LIST_ENTRY_CAP 2048

/* the JSON string of a mark */
static const char	*mark_name(t_mark mark)
{
	switch (mark)
	{
	case MARK_NONE:
		return ("");
	case MARK_FAV:
		return ("fav");
	case MARK_RECENT:
		return ("recent");
	case MARK_HIDDEN:
		return ("hidden");
	}
	assert(0 && "list: invalid mark");
	return ("");
}

/* B11: one theme as a JSON object, keys in the contract's order */
static void	entry_json(const t_entry *e, t_text *out)
{
	uint32_t	i;

	text_put(out, "{\"name\":");
	text_put_json(out, e->item.name);
	text_putf(out, ",\"dark\":%s,\"tint\":\"%s\",\"bg\":\"",
		e->item.is_dark ? "true" : "false",
		catalog_tint_name(e->item.tint));
	text_put_hex(out, e->item.bg);
	text_put(out, "\",\"fg\":\"");
	text_put_hex(out, e->fg);
	text_put(out, "\",\"palette\":[");
	for (i = 0; i < ANSI_COUNT; i++)
	{
		text_put(out, i == 0 ? "\"" : ",\"");
		text_put_hex(out, e->ansi[i]);
		text_put(out, "\"");
	}
	text_put(out, "],\"mark\":\"");
	text_put(out, mark_name(e->mark));
	text_put(out, "\"}");
}

/* B11: the list on stdout: a name a line, or one JSON array */
static t_code	list_print(const t_browse *b, bool json)
{
	char		buf[LIST_ENTRY_CAP];
	t_text		out;
	uint32_t	i;

	if (json)
		fputs("[", stdout);
	for (i = 0; i < b->count; i++)
	{
		out = text_init(buf, sizeof(buf));
		if (!json)
			text_put(&out, b->entry[i].item.name);
		else
			entry_json(&b->entry[i], &out);
		assert(!out.full && "list entry buffer overflow");
		if (json && i > 0)
			fputs(",", stdout);
		fputs(out.data, stdout);
		if (!json)
			fputs("\n", stdout);
	}
	if (json)
		fputs("]\n", stdout);
	return (cli_stdout_done());
}

/* B11: how many themes were skipped, said on stderr */
static void	skipped_say(const t_browse *b)
{
	if (b->skipped > 0)
		fprintf(stderr, "huewire: skipped %u themes\n", b->skipped);
}

/* B11, B16: `list [--json] [--all]`: every theme on stdout, in browse order */
t_code	cli_list(int argc, char *const *argv)
{
	bool		json;
	bool		all;
	t_pick		pick;
	t_browse	b;
	t_err		err;
	t_code		code;

	/* 1. the arguments: --json and --all */
	int			arg;

	json = false;
	all = false;
	for (arg = 2; arg < argc; arg++)
	{
		if (strcmp(argv[arg], "--json") == 0)
			json = true;
		else if (strcmp(argv[arg], "--all") == 0)
			all = true;
		else if (argv[arg][0] == '-')
			return (cli_fail_usage("unknown option", argv[arg]));
		else
			return (cli_fail_usage("unexpected argument", argv[arg]));
	}
	/* 2. the accent from config, then build the browse list */
	pick = (t_pick){NULL, NULL, NULL, false, ACCENT_BLUE};
	code = cli_pick_accent(&pick);
	if (code != CODE_DONE)
		return (code);
	if (all)
		err = browse_build_all(pick.accent, &b);
	else
		err = browse_build(pick.accent, &b);
	if (err != ERR_OK)
	{
		fprintf(stderr, "huewire: cannot list the themes\n");
		return (cli_code_of_err(err));
	}
	/* 3. print, say what was skipped, and free */
	code = list_print(&b, json);
	if (code == CODE_DONE)
		skipped_say(&b);
	browse_free(&b);
	return (code);
}
