/* core/settings/settings_json.c: the top-level "key": "..." string of a
** JSON object, replaced in place. A scanner, not a JSON library: it only
** needs to know where each string starts and ends, and how deep it is.
** core/settings/CONTRACT.md */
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
		p->i += 1 + (p->s[p->i] == '\\');
	p->i++;
	return (p->i <= p->len);
}

/* the string at p->i is a top-level key and the one we want: look at its
** value. OK: a string, at [*from, *to) with its quotes; NOT_FOUND: another
** kind of value. COUNT: not the one we want (p->i is past its colon). */
static t_err	check_key(const t_setting_in *in, t_scan *p, size_t *from,
					size_t *to)
{
	size_t	k0;
	bool	wanted;

	k0 = p->i + 1;
	if (!skip_string(p))
		return (ERR_BAD_INPUT);
	wanted = (p->i - 1 - k0 == strlen(in->key)
			&& memcmp(p->s + k0, in->key, p->i - 1 - k0) == 0);
	skip_ws(p);
	if (p->i >= p->len || p->s[p->i] != ':')
		return (ERR_BAD_INPUT);
	p->i++;
	skip_ws(p);
	if (!wanted)
		return (ERR_COUNT);
	if (p->i >= p->len || p->s[p->i] != '"')
		return (ERR_NOT_FOUND);
	*from = p->i;
	if (!skip_string(p))
		return (ERR_BAD_INPUT);
	*to = p->i;
	return (ERR_OK);
}

/* where the wanted string value is, [*from, *to) with its quotes */
static t_err	find_string(const t_setting_in *in, size_t *from, size_t *to)
{
	t_scan	p;
	t_err	err;
	size_t	depth;
	bool	key_next;
	char	c;

	p = (t_scan){in->text, in->len, 0};
	if (p.len >= 3 && memcmp(p.s, "\xef\xbb\xbf", 3) == 0)
		p.i = 3;
	skip_ws(&p);
	if (p.i >= p.len || p.s[p.i] != '{')
		return (ERR_BAD_INPUT);
	depth = 0;
	key_next = false;
	while (p.i < p.len)
	{
		c = p.s[p.i];
		if (c == '"')
		{
			err = ERR_COUNT;
			if (depth == 1 && key_next)
				err = check_key(in, &p, from, to);
			else if (!skip_string(&p))
				err = ERR_BAD_INPUT;
			key_next = false;
			if (err != ERR_COUNT)
				return (err);
			continue ;
		}
		depth += (c == '{' || c == '[');
		key_next = key_next || ((c == '{' || c == ',') && depth == 1);
		depth -= (c == '}' || c == ']');
		p.i++;
		if (depth == 0)
			return (ERR_NOT_FOUND);
	}
	return (ERR_BAD_INPUT);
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
	return (out->full ? ERR_NO_SPACE : ERR_OK);
}
