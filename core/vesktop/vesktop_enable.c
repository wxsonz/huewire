/* core/vesktop/vesktop_enable.c: VESKTOP_THEME in or out of Vencord's
** settings.json "enabledThemes" list, every other byte kept.
** core/vesktop/CONTRACT.md */
#include "vesktop.h"
#include "../text/text.h"
#include <string.h>

/* the list's place: its '[' and ']', the entry (start and end, or
** none), and the entries just before and after it */
typedef struct s_list
{
	size_t	open;
	size_t	close;
	size_t	first;
	size_t	last_end;
	bool	found;
	size_t	at;
	size_t	at_end;
	size_t	prev_end;
	size_t	next;
	bool	has_prev;
	bool	has_next;
}	t_list;

static size_t	skip_ws(const char *s, size_t len, size_t i)
{
	while (i < len && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n'
			|| s[i] == '\r'))
		i++;
	return (i);
}

/* the index after the string that starts at s[i] ('"'); len if unended */
static size_t	skip_str(const char *s, size_t len, size_t i)
{
	for (i++; i < len && s[i] != '"'; i++)
		if (s[i] == '\\')
			i++;
	return (i < len ? i + 1 : len);
}

/* the index after the value at s[i]: a string, or anything up to the
** ',' or closing bracket at its own depth */
static size_t	skip_value(const char *s, size_t len, size_t i)
{
	int	depth;

	if (i < len && s[i] == '"')
		return (skip_str(s, len, i));
	depth = 0;
	for (; i < len; i++)
	{
		if (s[i] == '"')
			i = skip_str(s, len, i) - 1;
		else if (s[i] == '{' || s[i] == '[')
			depth++;
		else if ((s[i] == '}' || s[i] == ']') && depth-- == 0)
			return (i);
		else if (s[i] == ',' && depth == 0)
			return (i);
	}
	return (len);
}

/* the '[' after the top-level key "enabledThemes", or len */
static size_t	find_key(const char *s, size_t len)
{
	static const char	key[] = "\"enabledThemes\"";
	size_t				i;
	size_t				start;
	size_t				end;

	i = skip_ws(s, len, skip_ws(s, len, 0) + 1);
	while (i < len && s[i] == '"')
	{
		start = i;
		end = skip_str(s, len, i);
		i = skip_ws(s, len, end);
		if (i >= len || s[i] != ':')
			return (len);
		i = skip_ws(s, len, i + 1);
		if (end - start == sizeof(key) - 1
			&& memcmp(s + start, key, sizeof(key) - 1) == 0)
			return (i < len && s[i] == '[' ? i : len);
		i = skip_ws(s, len, skip_value(s, len, i));
		if (i < len && s[i] == ',')
			i = skip_ws(s, len, i + 1);
	}
	return (len);
}

/* walks the list's entries and marks VESKTOP_THEME's; false when the
** list doesn't end */
static bool	list_scan(const char *s, size_t len, t_list *l)
{
	static const char	want[] = "\"" VESKTOP_THEME "\"";
	size_t				i;
	size_t				end;

	l->first = skip_ws(s, len, l->open + 1);
	l->last_end = l->open + 1;
	i = l->first;
	while (i < len && s[i] != ']')
	{
		end = skip_value(s, len, i);
		if (l->found && !l->has_next)
		{
			l->has_next = true;
			l->next = i;
		}
		if (!l->found && end - i == sizeof(want) - 1
			&& memcmp(s + i, want, sizeof(want) - 1) == 0)
		{
			l->found = true;
			l->at = i;
			l->at_end = end;
			l->has_prev = i != l->first;
			l->prev_end = l->last_end;
		}
		l->last_end = end;
		i = skip_ws(s, len, end);
		if (i < len && s[i] == ',')
			i = skip_ws(s, len, i + 1);
	}
	l->close = i;
	return (i < len);
}

/* text with [cut[0], cut[1]) taken out */
static void	cut_out(const char *s, size_t len, const size_t cut[2],
	t_text *out)
{
	text_putn(out, s, cut[0]);
	text_putn(out, s + cut[1], len - cut[1]);
}

t_err	vesktop_enable(const char *text, size_t len, bool add, t_text *out)
{
	static const char	entry[] = "\"" VESKTOP_THEME "\"";
	t_list				l;
	size_t				ws;
	size_t				cut[2];

	if (text == NULL)
		return (ERR_NOT_FOUND);
	ws = skip_ws(text, len, 0);
	if (ws >= len || text[ws] != '{')
		return (ERR_BAD_INPUT);
	memset(&l, 0, sizeof(l));
	l.open = find_key(text, len);
	if (l.open >= len || !list_scan(text, len, &l))
		return (ERR_NOT_FOUND);
	if (add == l.found)
		text_putn(out, text, len);
	else if (add)
	{
		/* last, after a comma and the space the first entry has */
		ws = l.first == l.close ? l.open + 1 : l.last_end;
		text_putn(out, text, ws);
		if (l.first != l.close)
		{
			text_put(out, ",");
			text_putn(out, text + l.open + 1, l.first - l.open - 1);
		}
		text_put(out, entry);
		text_putn(out, text + ws, len - ws);
	}
	else
	{
		cut[0] = l.has_prev ? l.prev_end : l.at;
		cut[1] = l.has_prev || !l.has_next ? l.at_end : l.next;
		cut_out(text, len, cut, out);
	}
	return (out->full ? ERR_NO_SPACE : ERR_OK);
}
