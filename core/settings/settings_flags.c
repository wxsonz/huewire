/* core/settings/settings_flags.c: a flag added to or taken out of an
** Exec= line and of a |-separated flag list. core/settings/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "../text/text.h"
#include "settings.h"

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

static t_err	done(const t_text *out)
{
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* 1 when the command (the span's bytes) is the program, or a path that
** ends with /program */
static bool	is_program(t_span cmd, const char *program)
{
	size_t	n;

	n = strlen(program);
	if (cmd.n == n)
		return (memcmp(cmd.s, program, n) == 0);
	return (cmd.n > n && cmd.s[cmd.n - n - 1] == '/'
		&& memcmp(cmd.s + cmd.n - n, program, n) == 0);
}

/* the next blank-separated word of the span at or after *i: it becomes
** [*a, *b); false when there is none */
static bool	next_word(t_span line, size_t *i, size_t *a, size_t *b)
{
	while (*i < line.n && is_blank(line.s[*i]))
		(*i)++;
	if (*i >= line.n)
		return (false);
	*a = *i;
	while (*i < line.n && !is_blank(line.s[*i]))
		(*i)++;
	*b = *i;
	return (true);
}

/* the rest of the line (after the command) with every `flag` word out,
** each with the blank before it */
static void	put_without(t_text *out, t_span rest, const char *flag)
{
	size_t	i;
	size_t	a;
	size_t	b;
	size_t	copied;

	i = 0;
	copied = 0;
	while (next_word(rest, &i, &a, &b))
	{
		if (b - a == strlen(flag) && memcmp(rest.s + a, flag, b - a) == 0)
		{
			text_putn(out, rest.s + copied, a - 1 - copied);
			copied = b;
		}
	}
	text_putn(out, rest.s + copied, rest.n - copied);
}

static bool	has_word(t_span rest, const char *flag)
{
	size_t	i;
	size_t	a;
	size_t	b;

	i = 0;
	while (next_word(rest, &i, &a, &b))
		if (b - a == strlen(flag) && memcmp(rest.s + a, flag, b - a) == 0)
			return (true);
	return (false);
}

/* one line (without its line end): changed when it is Exec= of the program */
static void	exec_line(const t_setting_in *in, bool add, t_text *out,
				t_span line)
{
	size_t	i;
	size_t	a;
	size_t	b;
	t_span	cmd;
	t_span	rest;

	i = 5;
	if (line.n < 5 || memcmp(line.s, "Exec=", 5) != 0
		|| !next_word(line, &i, &a, &b))
	{
		text_putn(out, line.s, line.n);
		return ;
	}
	cmd.s = line.s + a;
	cmd.n = b - a;
	rest.s = line.s + b;
	rest.n = line.n - b;
	text_putn(out, line.s, b);
	if (!is_program(cmd, in->key))
		text_putn(out, rest.s, rest.n);
	else if (!add)
		put_without(out, rest, in->value);
	else
	{
		if (!has_word(rest, in->value))
			text_putf(out, " %s", in->value);
		text_putn(out, rest.s, rest.n);
	}
}

t_err	settings_exec_flag(const t_setting_in *in, bool add, t_text *out)
{
	size_t	at;
	size_t	nl;
	size_t	end;
	t_span	line;

	assert(in->key != NULL && in->value != NULL);
	if (in->text == NULL)
		return (ERR_NOT_FOUND);
	at = 0;
	while (at < in->len)
	{
		nl = at;
		while (nl < in->len && in->text[nl] != '\n')
			nl++;
		end = nl;
		if (end > at && in->text[end - 1] == '\r')
			end--;
		line.s = in->text + at;
		line.n = end - at;
		exec_line(in, add, out, line);
		text_putn(out, in->text + end, nl < in->len ? nl + 1 - end : nl - end);
		at = nl + (nl < in->len);
	}
	return (done(out));
}

/* 1 when the |-separated word at *i (moved past its bar) is `flag`;
** it becomes [*a, *b) */
static bool	next_flag(t_span list, size_t *i, size_t *a, size_t *b)
{
	if (*i > list.n)
		return (false);
	*a = *i;
	*b = *a;
	while (*b < list.n && list.s[*b] != '|')
		(*b)++;
	*i = *b + 1;
	return (true);
}

static bool	is_flag(t_span list, size_t a, size_t b, const char *flag)
{
	return (b - a == strlen(flag) && memcmp(list.s + a, flag, b - a) == 0);
}

/* the list without its `flag` words, the others joined by | as before */
static void	put_list_without(t_text *out, t_span list, const char *flag)
{
	size_t	i;
	size_t	a;
	size_t	b;
	size_t	kept;

	i = 0;
	kept = 0;
	while (next_flag(list, &i, &a, &b))
	{
		if (is_flag(list, a, b, flag))
			continue ;
		if (kept > 0)
			text_put(out, "|");
		text_putn(out, list.s + a, b - a);
		kept++;
	}
}

static bool	list_has(t_span list, const char *flag)
{
	size_t	i;
	size_t	a;
	size_t	b;

	i = 0;
	while (next_flag(list, &i, &a, &b))
		if (is_flag(list, a, b, flag))
			return (true);
	return (false);
}

t_err	settings_flag_list(const t_setting_in *in, bool add, t_text *out)
{
	t_span	list;
	size_t	keep;

	assert(in->value != NULL);
	if (in->text == NULL)
		return (ERR_NOT_FOUND);
	list.s = in->text;
	list.n = in->len;
	while (list.n > 0 && (in->text[list.n - 1] == '\n'
			|| in->text[list.n - 1] == '\r'))
		list.n--;
	keep = in->len - list.n;
	if (add && !list_has(list, in->value))
	{
		text_putn(out, list.s, list.n);
		if (list.n > 0)
			text_put(out, "|");
		text_put(out, in->value);
	}
	else if (!add && list_has(list, in->value))
		put_list_without(out, list, in->value);
	else
		text_putn(out, list.s, list.n);
	text_putn(out, in->text + list.n, keep);
	return (done(out));
}
