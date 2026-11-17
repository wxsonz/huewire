/* core/settings/settings_json.c: the top-level "key": "..." string of a
** JSON object, replaced in place. A scanner, not a JSON library: it only
** needs to know where each value starts and ends. core/settings/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "../text/text.h"
#include "settings.h"
#include "settings_str.h"

typedef struct s_scan
{
	const char	*s;
	size_t		len;
	size_t		i;
}	t_scan;

static void	skip_ws(t_scan *p)
{
	while (p->i < p->len && strchr(" \t\r\n", p->s[p->i]) != NULL)
		p->i++;
}

/* past the string that starts at i; false when it never ends */
static bool	skip_string(t_scan *p)
{
	p->i++;
	while (p->i < p->len && p->s[p->i] != '"')
	{
		if (p->s[p->i] == '\\')
			p->i++;
		p->i++;
	}
	if (p->i >= p->len)
		return (false);
	p->i++;
	return (true);
}

/* past an object or array: strings are skipped whole, so a bracket in one
** doesn't count */
static bool	skip_nested(t_scan *p)
{
	size_t	depth;

	depth = 0;
	while (p->i < p->len)
	{
		if (p->s[p->i] == '"')
		{
			if (!skip_string(p))
				return (false);
			continue ;
		}
		if (p->s[p->i] == '{' || p->s[p->i] == '[')
			depth++;
		else if (p->s[p->i] == '}' || p->s[p->i] == ']')
			depth--;
		p->i++;
		if (depth == 0)
			return (true);
	}
	return (false);
}

/* past one value of any kind; false when there is none */
static bool	skip_value(t_scan *p)
{
	size_t	start;

	if (p->i >= p->len)
		return (false);
	if (p->s[p->i] == '"')
		return (skip_string(p));
	if (p->s[p->i] == '{' || p->s[p->i] == '[')
		return (skip_nested(p));
	start = p->i;
	while (p->i < p->len && strchr(" \t\r\n,]}", p->s[p->i]) == NULL)
		p->i++;
	return (p->i > start);
}

/* the member at p->i is the key we want: its value is a string at
** [*from, *to), quotes included; or ERR_NOT_FOUND when it is another kind.
** Any other member is skipped (p->i past it and its comma). */
static t_err	scan_member(const t_setting_in *in, t_scan *p, size_t *from,
					size_t *to)
{
	size_t	k0;
	size_t	k1;
	bool	wanted;

	if (p->s[p->i] != '"')
		return (ERR_BAD_INPUT);
	k0 = p->i + 1;
	if (!skip_string(p))
		return (ERR_BAD_INPUT);
	k1 = p->i - 1;
	skip_ws(p);
	if (p->i >= p->len || p->s[p->i] != ':')
		return (ERR_BAD_INPUT);
	p->i++;
	skip_ws(p);
	wanted = (k1 - k0 == strlen(in->key)
			&& memcmp(p->s + k0, in->key, k1 - k0) == 0);
	*from = p->i;
	if (wanted && (p->i >= p->len || p->s[p->i] != '"'))
		return (ERR_NOT_FOUND);
	if (!skip_value(p))
		return (ERR_BAD_INPUT);
	*to = p->i;
	if (wanted)
		return (ERR_OK);
	return (ERR_COUNT);
}

/* after a member: a comma and on (ERR_COUNT), the closing brace
** (ERR_NOT_FOUND: no more members) or junk */
static t_err	after_member(t_scan *p)
{
	skip_ws(p);
	if (p->i < p->len && p->s[p->i] == ',')
	{
		p->i++;
		return (ERR_COUNT);
	}
	if (p->i < p->len && p->s[p->i] == '}')
		return (ERR_NOT_FOUND);
	return (ERR_BAD_INPUT);
}

/* where the wanted string value is, [*from, *to) with its quotes */
static t_err	find_string(const t_setting_in *in, size_t *from, size_t *to)
{
	t_scan	p;
	t_err	err;

	p.s = in->text;
	p.len = in->len;
	p.i = 0;
	if (p.len >= 3 && memcmp(p.s, "\xef\xbb\xbf", 3) == 0)
		p.i = 3;
	skip_ws(&p);
	if (p.i >= p.len || p.s[p.i] != '{')
		return (ERR_BAD_INPUT);
	p.i++;
	skip_ws(&p);
	while (p.i < p.len && p.s[p.i] != '}')
	{
		err = scan_member(in, &p, from, to);
		if (err == ERR_COUNT)
			err = after_member(&p);
		if (err != ERR_COUNT)
			return (err);
		skip_ws(&p);
	}
	if (p.i >= p.len)
		return (ERR_BAD_INPUT);
	return (ERR_NOT_FOUND);
}

t_err	settings_json_string(const t_setting_in *in, t_text *out, t_text *old)
{
	size_t	from;
	size_t	to;
	t_err	err;

	assert(in->key != NULL);
	if (in->text == NULL)
		return (ERR_NOT_FOUND);
	if (in->value == NULL)
		return (ERR_BAD_INPUT);
	err = find_string(in, &from, &to);
	if (err != ERR_OK)
		return (err);
	if (old != NULL)
	{
		settings_put_unquoted(old, in->text + from + 1, to - from - 2);
		if (old->full)
			return (ERR_NO_SPACE);
	}
	text_putn(out, in->text, from);
	settings_put_quoted(out, in->value, strlen(in->value));
	text_putn(out, in->text + to, in->len - to);
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}
