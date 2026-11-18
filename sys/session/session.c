/* sys/session/session.c: one browse in the window: open, preview, commit
** and cancel. sys/session/CONTRACT.md */
#include "session.h"
#include "../../core/scheme/scheme.h"
#include "../../core/text/text.h"
#include "../config/sysconfig.h"
#include "../library/library.h"
#include "../state/state.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* what went wrong loading or building a theme, by error */
static const char *const	ERR_WHAT[ERR_COUNT] = {
	"no error",
	"not built",
	"refused: too big, or not a theme name or file",
	"no such theme",
	"out of space",
	"cannot be read"
};

/* one theme by name into out, built with accent; err gets a line on
** failure (as cli/choice.c's side_add and cli/report.c) */
static t_err	side_add(const char *theme, t_accent accent, t_scheme *out,
					t_text *err)
{
	t_raw	raw;
	t_err	e;

	/* 1. find, read and parse the theme */
	e = library_load(theme, &raw);
	if (e == ERR_OK)
		e = scheme_build(&raw, accent, out);
	if (e != ERR_OK)
	{
		assert((unsigned)e < ERR_COUNT && "session: unknown error");
		text_putf(err, "huewire: theme '%s': %s\n", theme, ERR_WHAT[e]);
	}
	return (e);
}

/* the index where the browse list opens: the saved theme, or for a pair
** the dark theme, else the light theme; 0 when none or not listed */
static uint32_t	start_find(const t_browse *b, const t_choice *start)
{
	uint32_t	idx;

	if (start->count == 0)
		return (0);
	if (start->count == 2)
	{
		idx = browse_find(b, start->name[1]);
		if (idx == b->count)
			idx = browse_find(b, start->name[0]);
	}
	else
		idx = browse_find(b, start->name[0]);
	if (idx < b->count)
		return (idx);
	return (0);
}

t_err	session_open(t_session *out, t_apply_log *log)
{
	t_config	cfg;
	t_err		e;

	assert(out != NULL && log != NULL && "session_open: NULL argument");
	memset(out, 0, sizeof(*out));
	/* 1. load the config for its accent; a refusal leaves its error line */
	e = config_load(&cfg, &log->err);
	if (e != ERR_OK)
	{
		if (log->err.len == 0)
			text_put(&log->err, "huewire: config: refused\n");
		else if (log->err.data[log->err.len - 1] != '\n')
			text_put(&log->err, "\n");
		return (e);
	}
	/* 2. build the browse list with the config's accent */
	e = browse_build(cfg.accent, &out->browse);
	if (e != ERR_OK)
	{
		text_put(&log->err, "huewire: cannot list the themes\n");
		memset(out, 0, sizeof(*out));
		return (e);
	}
	/* 3. load the saved choice, and locate where the list opens */
	e = state_load(&out->start);
	if (e != ERR_OK)
	{
		browse_free(&out->browse);
		memset(out, 0, sizeof(*out));
		text_put(&log->err,
			"huewire: state: refused, unreadable or unwritable\n");
		return (e);
	}
	out->accent = cfg.accent;
	out->start_index = start_find(&out->browse, &out->start);
	return (ERR_OK);
}

void	session_close(t_session *s)
{
	assert(s != NULL && "session_close: NULL session");
	browse_free(&s->browse);
	memset(s, 0, sizeof(*s));
}

t_err	session_preview(const t_session *s, uint32_t i, t_tier upto,
			t_apply_log *log)
{
	t_schemes	schemes;
	t_err		e;

	assert(s != NULL && log != NULL && "session_preview: NULL argument");
	/* 1. entry i must exist */
	if (i >= s->browse.count)
	{
		text_putf(&log->err, "huewire: session: theme index %u out of range\n",
			(unsigned)i);
		return (ERR_BAD_INPUT);
	}
	/* 2. build entry i's single scheme with the session's accent */
	schemes.count = 1;
	schemes.side[0] = SIDE_SINGLE;
	e = side_add(s->browse.entry[i].item.name, s->accent, &schemes.scheme[0],
			&log->err);
	if (e != ERR_OK)
		return (e);
	/* 3. recolour up to the requested tier without saving state */
	return (recolour_run(upto, &schemes, log));
}

t_err	session_commit(const t_session *s, uint32_t i, t_apply_log *log)
{
	t_choice	choice;
	t_err		e;

	assert(s != NULL && log != NULL && "session_commit: NULL argument");
	/* 1. recolour every configured target, as set does */
	e = session_preview(s, i, TIER_ALL, log);
	if (e != ERR_OK)
		return (e);
	/* 2. save that one theme as the chosen state */
	memset(&choice, 0, sizeof(choice));
	choice.count = 1;
	snprintf(choice.name[0], sizeof(choice.name[0]), "%s",
		s->browse.entry[i].item.name);
	e = state_save(&choice);
	if (e != ERR_OK)
		text_put(&log->err,
			"huewire: state: refused, unreadable or unwritable\n");
	return (e);
}

t_err	session_cancel(const t_session *s, t_apply_log *log)
{
	t_schemes	schemes;
	t_err		e;

	assert(s != NULL && log != NULL && "session_cancel: NULL argument");
	/* 1. nothing was saved before the browse */
	if (s->start.count == 0)
	{
		text_put(&log->out, "nothing saved to go back to\n");
		return (ERR_OK);
	}
	assert(s->start.count <= 2 && "session_cancel: bad start count");
	/* 2. build the start choice's schemes (one, or light then dark) */
	if (s->start.count == 1)
	{
		schemes.count = 1;
		schemes.side[0] = SIDE_SINGLE;
		e = side_add(s->start.name[0], s->accent, &schemes.scheme[0],
				&log->err);
	}
	else
	{
		schemes.count = 2;
		schemes.side[0] = SIDE_LIGHT;
		schemes.side[1] = SIDE_DARK;
		e = side_add(s->start.name[0], s->accent, &schemes.scheme[0],
				&log->err);
		if (e == ERR_OK)
			e = side_add(s->start.name[1], s->accent, &schemes.scheme[1],
					&log->err);
	}
	if (e != ERR_OK)
		return (e);
	/* 3. recolour live and settled targets back, without saving state */
	return (recolour_run(TIER_SETTLED, &schemes, log));
}

t_err	session_mark(t_session *s, uint32_t i, t_mark_op op)
{
	t_marks	*marks;
	t_err	e;

	assert(s != NULL && "session_mark: NULL session");
	/* 1. entry i must exist */
	if (i >= s->browse.count)
		return (ERR_BAD_INPUT);
	marks = malloc(sizeof(*marks));
	if (marks == NULL)
		return (ERR_NO_SPACE);
	/* 2. load, change and save the marks; the list's order stays */
	e = marks_load(marks);
	if (e == ERR_OK)
		e = marks_apply(marks, op, s->browse.entry[i].item.name);
	if (e == ERR_OK)
		e = marks_save(marks);
	if (e == ERR_OK)
		s->browse.entry[i].mark = marks_of(marks,
				s->browse.entry[i].item.name);
	free(marks);
	return (e);
}
