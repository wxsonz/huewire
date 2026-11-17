/* core/settings/settings_toml.c: one `key = "value"` line in a TOML
** section, read, set or taken out. core/settings/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "../text/text.h"
#include "settings.h"
#include "settings_str.h"

/* where a section is: its header line, its first body line, and the start
** of the next header line (or the text's end) */
typedef struct s_sec
{
	size_t	head;
	size_t	body;
	size_t	end;
}	t_sec;

/* where a key's line is; tok..tok_end is its value (a quoted string when
** is_str, else the rest of the line) */
typedef struct s_key
{
	size_t	line;
	size_t	next;
	size_t	name;
	size_t	tok;
	size_t	tok_end;
	bool	is_str;
}	t_key;

/* the start of the line after the one at `at`; *end is where its text
** stops (before its \r\n or \n) */
static size_t	line_next(const t_setting_in *in, size_t at, size_t *end)
{
	size_t	i;

	i = at;
	while (i < in->len && in->text[i] != '\n')
		i++;
	*end = i;
	if (i < in->len)
	{
		i++;
		if (*end > at && in->text[*end - 1] == '\r')
			(*end)--;
	}
	return (i);
}

static size_t	skip_blank(const t_setting_in *in, size_t i, size_t end)
{
	while (i < end && (in->text[i] == ' ' || in->text[i] == '\t'))
		i++;
	return (i);
}

/* 1 when the line [at, end) is `[section]` (a comment may follow) */
static bool	is_this_header(const t_setting_in *in, size_t at, size_t end)
{
	size_t	i;
	size_t	n;

	n = strlen(in->section);
	i = skip_blank(in, at, end);
	if (i >= end || in->text[i] != '[')
		return (false);
	i = skip_blank(in, i + 1, end);
	if (i + n > end || memcmp(in->text + i, in->section, n) != 0)
		return (false);
	i = skip_blank(in, i + n, end);
	return (i < end && in->text[i] == ']');
}

/* 1 when the line [at, end) is some table header */
static bool	is_a_header(const t_setting_in *in, size_t at, size_t end)
{
	size_t	i;

	i = skip_blank(in, at, end);
	return (i < end && in->text[i] == '[');
}

static bool	find_section(const t_setting_in *in, t_sec *sec)
{
	size_t	at;
	size_t	next;
	size_t	end;
	bool	found;

	found = false;
	at = 0;
	while (in->text != NULL && at < in->len)
	{
		next = line_next(in, at, &end);
		if (!found && is_this_header(in, at, end))
		{
			found = true;
			sec->head = at;
			sec->body = next;
		}
		else if (found && is_a_header(in, at, end))
		{
			sec->end = at;
			return (true);
		}
		at = next;
	}
	sec->end = in->len;
	return (found);
}

/* the value on the line, after the `=` at j: a "..." or '...' string */
static void	read_value(const t_setting_in *in, size_t j, size_t end, t_key *k)
{
	size_t	e;
	char	q;

	k->tok = skip_blank(in, j + 1, end);
	k->tok_end = end;
	k->is_str = false;
	if (k->tok >= end)
		return ;
	q = in->text[k->tok];
	if (q != '"' && q != '\'')
		return ;
	e = k->tok + 1;
	while (e < end && in->text[e] != q)
	{
		if (q == '"' && in->text[e] == '\\')
			e++;
		e++;
	}
	if (e < end)
	{
		k->tok_end = e + 1;
		k->is_str = true;
	}
}

/* the key's first line in the section */
static bool	find_key(const t_setting_in *in, const t_sec *sec, t_key *k)
{
	size_t	at;
	size_t	next;
	size_t	end;
	size_t	i;
	size_t	n;

	n = strlen(in->key);
	at = sec->body;
	while (at < sec->end)
	{
		next = line_next(in, at, &end);
		i = skip_blank(in, at, end);
		if (i + n < end && memcmp(in->text + i, in->key, n) == 0)
		{
			k->line = at;
			k->next = next;
			k->name = i;
			i = skip_blank(in, i + n, end);
			if (i < end && in->text[i] == '=')
			{
				read_value(in, i, end, k);
				return (true);
			}
		}
		at = next;
	}
	return (false);
}

static t_err	done(const t_text *out)
{
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

t_err	settings_toml_value(const t_setting_in *in, t_text *out)
{
	t_sec	sec;
	t_key	k;

	assert(in->section != NULL && in->key != NULL);
	if (!find_section(in, &sec) || !find_key(in, &sec, &k) || !k.is_str)
		return (ERR_NOT_FOUND);
	if (in->text[k.tok] == '"')
		settings_put_unquoted(out, in->text + k.tok + 1,
			k.tok_end - k.tok - 2);
	else
		text_putn(out, in->text + k.tok + 1, k.tok_end - k.tok - 2);
	return (done(out));
}

/* the text's line ending: \r\n when its first line has one */
static const char	*eol_of(const t_setting_in *in)
{
	const char	*nl;

	if (in->text == NULL)
		return ("\n");
	nl = memchr(in->text, '\n', in->len);
	if (nl != NULL && nl > in->text && nl[-1] == '\r')
		return ("\r\n");
	return ("\n");
}

static void	put_range(t_text *out, const t_setting_in *in, size_t a, size_t b)
{
	if (b > a)
		text_putn(out, in->text + a, b - a);
}

static void	put_key_line(t_text *out, const t_setting_in *in)
{
	text_put(out, in->key);
	text_put(out, " = ");
	settings_put_quoted(out, in->value, strlen(in->value));
}

/* no such section: `[section]`, the key, and an empty line, then the text */
static void	set_new_section(const t_setting_in *in, t_text *out)
{
	const char	*eol;

	eol = eol_of(in);
	text_put(out, "[");
	text_put(out, in->section);
	text_put(out, "]");
	text_put(out, eol);
	put_key_line(out, in);
	text_put(out, eol);
	if (in->text != NULL && in->len > 0)
	{
		text_put(out, eol);
		put_range(out, in, 0, in->len);
	}
}

/* the section has no such key: a new line right after the header */
static void	set_new_key(const t_setting_in *in, const t_sec *sec, t_text *out)
{
	const char	*eol;

	eol = eol_of(in);
	if (in->text[in->len - 1] != '\n' && sec->body == in->len)
	{
		put_range(out, in, 0, in->len);
		text_put(out, eol);
		put_key_line(out, in);
		return ;
	}
	put_range(out, in, 0, sec->body);
	put_key_line(out, in);
	text_put(out, eol);
	put_range(out, in, sec->body, in->len);
}

/* the key is there: its string's bytes change; another kind of value
** makes the rest of the line `key = "value"` */
static void	set_old_key(const t_setting_in *in, const t_key *k, t_text *out)
{
	size_t	end;

	if (k->is_str)
	{
		put_range(out, in, 0, k->tok);
		settings_put_quoted(out, in->value, strlen(in->value));
		put_range(out, in, k->tok_end, in->len);
		return ;
	}
	line_next(in, k->line, &end);
	put_range(out, in, 0, k->name);
	put_key_line(out, in);
	put_range(out, in, end, in->len);
}

static bool	all_blank(const t_setting_in *in, size_t a, size_t b)
{
	while (a < b)
	{
		if (!strchr(" \t\r\n", in->text[a]))
			return (false);
		a++;
	}
	return (true);
}

/* where the text goes on once the section and its key are out: the
** section's end when only empty lines are left in it; or, for the shape
** set_new_section writes (the section on top, the key, one empty line),
** the line after that empty line, since the text below it had no section
** of its own and the new header took it in. SIZE_MAX: the section stays. */
static size_t	section_cut(const t_setting_in *in, const t_sec *sec,
					const t_key *k)
{
	size_t	end;
	size_t	next;

	if (all_blank(in, sec->body, k->line) && all_blank(in, k->next, sec->end))
		return (sec->end);
	if (sec->head == 0 && k->line == sec->body && k->next < in->len)
	{
		next = line_next(in, k->next, &end);
		if (end == k->next)
			return (next);
	}
	return (SIZE_MAX);
}

/* the key's line out; then a section with only empty lines left goes */
static void	take_out(const t_setting_in *in, t_text *out)
{
	t_sec	sec;
	t_key	k;
	size_t	from;
	size_t	cut;

	if (in->text == NULL)
		return ;
	if (!find_section(in, &sec) || !find_key(in, &sec, &k))
	{
		put_range(out, in, 0, in->len);
		return ;
	}
	cut = section_cut(in, &sec, &k);
	if (cut != SIZE_MAX)
	{
		put_range(out, in, 0, sec.head);
		put_range(out, in, cut, in->len);
		return ;
	}
	from = k.line;
	if (k.next == in->len && in->text[in->len - 1] != '\n' && from > 0)
	{
		from--;
		if (from > 0 && in->text[from - 1] == '\r')
			from--;
	}
	put_range(out, in, 0, from);
	put_range(out, in, k.next, in->len);
}

t_err	settings_toml_set(const t_setting_in *in, t_text *out)
{
	t_sec	sec;
	t_key	k;

	assert(in->section != NULL && in->key != NULL);
	if (in->value == NULL)
		take_out(in, out);
	else if (!find_section(in, &sec))
		set_new_section(in, out);
	else if (!find_key(in, &sec, &k))
		set_new_key(in, &sec, out);
	else
		set_old_key(in, &k, out);
	return (done(out));
}
