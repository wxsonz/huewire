/* core/settings/settings_flags.c: a flag added to or taken out of an
** Exec= line and of a |-separated flag list. core/settings/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "../text/text.h"
#include "settings.h"
#include "settings_str.h"

/* a piece of the text */
typedef struct s_span
{
	const char	*s;
	size_t		n;
}	t_span;

static bool	is_blank(char c)
{
	return (c == ' ' || c == '\t');
}

/* the next word of the span at or after *i, as [*a, *b): blank-separated
** (sep ' ': runs of blanks skipped) or |-separated (sep '|': empty words
** count); false when there is none */
static bool	next_word(t_span l, char sep, size_t *i, size_t *a)
{
	if (sep == ' ')
		while (*i < l.n && is_blank(l.s[*i]))
			(*i)++;
	if (*i > l.n || (sep == ' ' && *i == l.n))
		return (false);
	*a = *i;
	while (*i < l.n && l.s[*i] != sep && !(sep == ' ' && is_blank(l.s[*i])))
		(*i)++;
	return (true);
}

/* 1 when the word [a, b) of the span is `flag` */
static bool	is_flag(t_span l, size_t a, size_t b, const char *flag)
{
	return (b - a == strlen(flag) && memcmp(l.s + a, flag, b - a) == 0);
}

static bool	has_word(t_span l, char sep, const char *flag)
{
	size_t	i;
	size_t	a;

	i = 0;
	while (next_word(l, sep, &i, &a))
	{
		if (is_flag(l, a, i, flag))
			return (true);
		i += (sep == '|');
	}
	return (false);
}

/* the span with every `flag` word out; for blanks each with the blank
** before it, for | the others joined by | as before */
static void	put_without(t_text *out, t_span l, char sep, const char *flag)
{
	size_t	i;
	size_t	a;
	size_t	copied;
	size_t	kept;
	bool	hit;

	i = 0;
	copied = 0;
	kept = 0;
	while (next_word(l, sep, &i, &a))
	{
		hit = is_flag(l, a, i, flag);
		if (sep == ' ' && hit)
		{
			text_putn(out, l.s + copied, a - 1 - copied);
			copied = i;
		}
		else if (sep == '|' && !hit)
		{
			if (kept++ > 0)
				text_put(out, "|");
			text_putn(out, l.s + a, i - a);
		}
		i += (sep == '|');
	}
	if (sep == ' ')
		text_putn(out, l.s + copied, l.n - copied);
}

/* one line (without its line end): changed when it is Exec= of the program */
static void	exec_line(const t_setting_in *in, bool add, t_text *out, t_span l)
{
	size_t	i;
	size_t	a;
	size_t	n;
	t_span	rest;

	i = 5;
	if (l.n < 5 || memcmp(l.s, "Exec=", 5) != 0 || !next_word(l, ' ', &i, &a))
	{
		text_putn(out, l.s, l.n);
		return ;
	}
	n = strlen(in->key);
	rest.s = l.s + i;
	rest.n = l.n - i;
	text_putn(out, l.s, i);
	if (!(i - a == n || (i - a > n && l.s[i - n - 1] == '/'))
		|| memcmp(l.s + i - n, in->key, n) != 0)
		text_putn(out, rest.s, rest.n);
	else if (!add)
		put_without(out, rest, ' ', in->value);
	else
	{
		if (!has_word(rest, ' ', in->value))
			text_putf(out, " %s", in->value);
		text_putn(out, rest.s, rest.n);
	}
}

t_err	settings_exec_flag(const t_setting_in *in, bool add, t_text *out)
{
	size_t	at;
	size_t	next;
	size_t	end;
	t_span	line;

	assert(in->key != NULL && in->value != NULL);
	if (in->text == NULL)
		return (ERR_NOT_FOUND);
	for (at = 0; at < in->len; at = next)
	{
		next = settings_line_next(in, at, &end);
		line.s = in->text + at;
		line.n = end - at;
		exec_line(in, add, out, line);
		text_putn(out, in->text + end, next - end);
	}
	return (out->full ? ERR_NO_SPACE : ERR_OK);
}

t_err	settings_flag_list(const t_setting_in *in, bool add, t_text *out)
{
	t_span	list;
	size_t	keep;
	bool	has;

	assert(in->value != NULL);
	if (in->text == NULL)
		return (ERR_NOT_FOUND);
	list.s = in->text;
	list.n = in->len;
	while (list.n > 0 && strchr("\r\n", in->text[list.n - 1]) != NULL)
		list.n--;
	keep = in->len - list.n;
	has = has_word(list, '|', in->value);
	if (add && !has)
	{
		text_putn(out, list.s, list.n);
		text_put(out, list.n > 0 ? "|" : "");
		text_put(out, in->value);
	}
	else if (!add && has)
		put_without(out, list, '|', in->value);
	else
		text_putn(out, list.s, list.n);
	text_putn(out, in->text + list.n, keep);
	return (out->full ? ERR_NO_SPACE : ERR_OK);
}
