/* cli/marks/marks.c: `fav`, `unfav`, `hide`, `unhide` and `marks`:
** they parse and print; every decision is in sys/marks.
** cli/marks/CONTRACT.md */
#include "../cli.h"
#include "../../core/text/text.h"
#include "../../sys/library/library.h"
#include "../../sys/marks/marks.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* room for one JSON-escaped theme name */
#define MARKS_JSON_CAP 2048

/* the command word of op */
static const char	*op_name(t_mark_op op)
{
	switch (op)
	{
	case MARK_OP_FAV:
		return ("fav");
	case MARK_OP_UNFAV:
		return ("unfav");
	case MARK_OP_HIDE:
		return ("hide");
	case MARK_OP_UNHIDE:
		return ("unhide");
	}
	assert(0 && "marks: invalid op");
	return ("");
}

/* 1 when two name arrays hold the same strings in the same order */
static bool	names_equal(const char a[][NAME_MAX_LEN], uint32_t na,
	const char b[][NAME_MAX_LEN], uint32_t nb)
{
	uint32_t	i;

	if (na != nb)
		return (false);
	for (i = 0; i < na; i++)
	{
		if (strcmp(a[i], b[i]) != 0)
			return (false);
	}
	return (true);
}

/* 1 when a and b hold the same marks in the same order */
static bool	marks_equal(const t_marks *a, const t_marks *b)
{
	return (names_equal(a->fav, a->nfav, b->fav, b->nfav)
		&& names_equal(a->recent, a->nrecent, b->recent, b->nrecent)
		&& names_equal(a->hidden, a->nhidden, b->hidden, b->nhidden));
}

/* one stderr line and exit code for a sys/marks error */
static t_code	fail_marks(t_err err)
{
	if (err == ERR_NO_SPACE)
	{
		fprintf(stderr, "huewire: marks: full\n");
		return (CODE_INTERNAL);
	}
	fprintf(stderr, "huewire: marks: refused, unreadable or unwritable\n");
	return (cli_code_of_err(err));
}

/* B18: one <theme> argument, no options */
static t_code	parse_theme(int argc, char *const *argv, const char **theme)
{
	int	arg;

	*theme = NULL;
	for (arg = 2; arg < argc; arg++)
	{
		if (argv[arg][0] == '-')
			return (cli_fail_usage("unknown option", argv[arg]));
		if (*theme != NULL)
			return (cli_fail_usage("unexpected argument", argv[arg]));
		*theme = argv[arg];
	}
	if (*theme == NULL)
		return (cli_fail_usage("missing argument for", argv[1]));
	return (CODE_DONE);
}

/* B15, B16, B18: fav, unfav, hide, unhide <theme> */
static t_code	mark_run(int argc, char *const *argv, t_mark_op op)
{
	const char	*theme;
	t_raw		raw;
	t_marks		*before;
	t_marks		*after;
	t_err		err;
	t_code		code;

	/* 1. one theme argument */
	code = parse_theme(argc, argv, &theme);
	if (code != CODE_DONE)
		return (code);
	/* 2. the theme must exist in the library */
	err = library_load(theme, &raw);
	if (err == ERR_NOT_FOUND)
	{
		fprintf(stderr, "huewire: no theme '%s'\n", theme);
		return (CODE_NOT_FOUND);
	}
	if (err != ERR_OK)
		return (cli_fail_theme(err, theme));
	/* 3. load marks, apply op, and save when changed */
	before = malloc(sizeof(*before));
	after = malloc(sizeof(*after));
	if (before == NULL || after == NULL)
	{
		free(before);
		free(after);
		fprintf(stderr, "huewire: marks: out of memory\n");
		return (CODE_INTERNAL);
	}
	err = marks_load(before);
	if (err == ERR_OK)
	{
		*after = *before;
		err = marks_apply(after, op, theme);
	}
	if (err != ERR_OK)
	{
		free(before);
		free(after);
		return (fail_marks(err));
	}
	if (marks_equal(before, after))
	{
		free(before);
		free(after);
		printf("%s: already so\n", theme);
		return (cli_stdout_done());
	}
	err = marks_save(after);
	free(before);
	free(after);
	if (err != ERR_OK)
		return (fail_marks(err));
	/* 4. print what changed */
	printf("%s: %s\n", op_name(op), theme);
	return (cli_stdout_done());
}

/* one `"key":[...]` member of `marks --json` */
static void	json_list(const char *key, const char items[][NAME_MAX_LEN],
	uint32_t count, bool comma)
{
	char		buf[MARKS_JSON_CAP];
	t_text		out;
	uint32_t	i;

	if (comma)
		fputs(",", stdout);
	printf("\"%s\":[", key);
	for (i = 0; i < count; i++)
	{
		out = text_init(buf, sizeof(buf));
		text_put_json(&out, items[i]);
		assert(!out.full && "marks: JSON name overflow");
		if (i > 0)
			fputs(",", stdout);
		fputs(out.data, stdout);
	}
	fputs("]", stdout);
}

/* B15, B17: `marks --json` */
static t_code	marks_print_json(const t_marks *m)
{
	fputs("{", stdout);
	json_list("fav", m->fav, m->nfav, false);
	json_list("recent", m->recent, m->nrecent, true);
	json_list("hidden", m->hidden, m->nhidden, true);
	fputs("}\n", stdout);
	return (cli_stdout_done());
}

/* B15: `marks` plain lines: fav, recent, hidden, each in order */
static t_code	marks_print_plain(const t_marks *m)
{
	uint32_t	i;

	for (i = 0; i < m->nfav; i++)
		printf("fav %s\n", m->fav[i]);
	for (i = 0; i < m->nrecent; i++)
		printf("recent %s\n", m->recent[i]);
	for (i = 0; i < m->nhidden; i++)
		printf("hidden %s\n", m->hidden[i]);
	return (cli_stdout_done());
}

t_code	cli_fav(int argc, char *const *argv)
{
	return (mark_run(argc, argv, MARK_OP_FAV));
}

t_code	cli_unfav(int argc, char *const *argv)
{
	return (mark_run(argc, argv, MARK_OP_UNFAV));
}

t_code	cli_hide(int argc, char *const *argv)
{
	return (mark_run(argc, argv, MARK_OP_HIDE));
}

t_code	cli_unhide(int argc, char *const *argv)
{
	return (mark_run(argc, argv, MARK_OP_UNHIDE));
}

/* B15, B17: `marks [--json]` */
t_code	cli_marks(int argc, char *const *argv)
{
	bool	json;
	t_marks	*m;
	t_err	err;
	t_code	code;

	/* 1. arguments: only --json */
	int		arg;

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
	/* 2. load the marks (or Ghostty's seed when there is no file) */
	m = malloc(sizeof(*m));
	if (m == NULL)
	{
		fprintf(stderr, "huewire: marks: out of memory\n");
		return (CODE_INTERNAL);
	}
	err = marks_load(m);
	if (err != ERR_OK)
	{
		free(m);
		return (fail_marks(err));
	}
	/* 3. print as JSON or plain lines, and free */
	code = json ? marks_print_json(m) : marks_print_plain(m);
	free(m);
	return (code);
}
