/* core/config/config.c: huewire's config text (a TOML subset) into a
** t_config. core/config/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "config.h"
#include "../scheme/scheme.h"
#include "../text/text.h"

# define CONFIG_MAX_LEN (1024 * 1024)
# define NEST_MAX 16

/* where the parser is: the text, the line, and what the config has so far */
typedef struct s_parse
{
	const char	*text;
	size_t		len;
	size_t		pos;
	uint32_t	line;
	size_t		scope;
	bool		in_table;
	bool		accounts_set;
	t_config	*out;
	t_text		*err;
}	t_parse;

/* a string being decoded; data NULL means check it and keep nothing */
typedef struct s_sbuf
{
	char	*data;
	size_t	cap;
	size_t	len;
}	t_sbuf;

static t_err	skip_value(t_parse *p, uint32_t depth);

void	config_defaults(t_config *out)
{
	memset(out, 0, sizeof(*out));
	out->accent = ACCENT_BLUE;
	out->kde_side = SIDE_DARK;
	out->claude_side = SIDE_DARK;
	out->naccounts = 1;
	strcpy(out->account[0].dir, "~/.claude");
	out->account[0].colour = ACCENT_BLUE;
}

/* every error is one line: config.toml:<line>: <what> */
static t_err	fail(const t_parse *p, const char *what)
{
	text_putf(p->err, "config.toml:%u: %s", p->line, what);
	return (ERR_BAD_INPUT);
}

static t_err	fail_key(const t_parse *p, const char *key, const char *what)
{
	text_putf(p->err, "config.toml:%u: ", p->line);
	text_put_json(p->err, key);
	text_putf(p->err, " %s", what);
	return (ERR_BAD_INPUT);
}

/* the character `ahead` bytes on, or NUL at the end (the text has no NUL) */
static char	peek_at(const t_parse *p, size_t ahead)
{
	if (p->pos + ahead >= p->len)
		return ('\0');
	return (p->text[p->pos + ahead]);
}

static char	peek(const t_parse *p)
{
	return (peek_at(p, 0));
}

static bool	is_digit(char c)
{
	return (c >= '0' && c <= '9');
}

static bool	is_bare(char c)
{
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || is_digit(c)
		|| c == '_' || c == '-');
}

static void	skip_ws(t_parse *p)
{
	char	c;

	c = peek(p);
	while (c == ' ' || c == '\t' || c == '\r')
	{
		p->pos++;
		c = peek(p);
	}
}

/* a # comment runs to the end of the line; the newline stays */
static void	skip_comment(t_parse *p)
{
	const char	*nl;

	if (peek(p) != '#')
		return ;
	nl = memchr(p->text + p->pos, '\n', p->len - p->pos);
	if (nl == NULL)
		p->pos = p->len;
	else
		p->pos = (size_t)(nl - p->text);
}

/* blanks, comments and newlines: what lies between statements */
static void	skip_filler(t_parse *p)
{
	while (1)
	{
		skip_ws(p);
		skip_comment(p);
		if (peek(p) != '\n')
			return ;
		p->pos++;
		p->line++;
	}
}

/* after a statement: only a comment may follow, then the newline */
static t_err	end_of_line(t_parse *p)
{
	skip_ws(p);
	skip_comment(p);
	if (peek(p) == '\n')
	{
		p->pos++;
		p->line++;
		return (ERR_OK);
	}
	if (p->pos < p->len)
		return (fail(p, "unexpected text at the end of the line"));
	return (ERR_OK);
}

static t_sbuf	sbuf_init(char *data, size_t cap)
{
	t_sbuf	sb;

	sb.data = data;
	sb.cap = cap;
	sb.len = 0;
	if (data != NULL)
		data[0] = '\0';
	return (sb);
}

/* false when c doesn't fit; the data stays NUL-terminated */
static bool	sbuf_put(t_sbuf *sb, char c)
{
	if (sb->data == NULL)
		return (true);
	if (sb->len + 1 >= sb->cap)
		return (false);
	sb->data[sb->len] = c;
	sb->len++;
	sb->data[sb->len] = '\0';
	return (true);
}

/* cp is below 0x10000: one to three bytes */
static bool	sbuf_put_utf8(t_sbuf *sb, uint32_t cp)
{
	char		bytes[3];
	uint32_t	count;

	/* 1. the bytes */
	if (cp < 0x80)
	{
		bytes[0] = (char)cp;
		count = 1;
	}
	else if (cp < 0x800)
	{
		bytes[0] = (char)(0xc0 | (cp >> 6));
		bytes[1] = (char)(0x80 | (cp & 0x3f));
		count = 2;
	}
	else
	{
		bytes[0] = (char)(0xe0 | (cp >> 12));
		bytes[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
		bytes[2] = (char)(0x80 | (cp & 0x3f));
		count = 3;
	}
	/* 2. put them */
	uint32_t	i;

	for (i = 0; i < count; i++)
	{
		if (!sbuf_put(sb, bytes[i]))
			return (false);
	}
	return (true);
}

static int32_t	hex_value(char c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

/* the four digits after \u (the \u is read): one UTF-8 character */
static t_err	read_u_escape(t_parse *p, t_sbuf *sb)
{
	uint32_t	cp;

	/* 1. four hex digits */
	uint32_t	i;
	int32_t		digit;

	cp = 0;
	for (i = 0; i < 4; i++)
	{
		digit = hex_value(peek(p));
		if (digit < 0)
			return (fail(p, "\\u needs four hex digits"));
		cp = cp * 16 + (uint32_t)digit;
		p->pos++;
	}
	/* 2. a NUL would end the C string; a surrogate is not a character */
	if (cp == 0 || (cp >= 0xd800 && cp <= 0xdfff))
		return (fail(p, "\\u is not a character this config can hold"));
	/* 3. keep it */
	if (!sbuf_put_utf8(sb, cp))
		return (fail(p, "string too long"));
	return (ERR_OK);
}

/* at a backslash in a basic string: \" \\ \n \t \uXXXX */
static t_err	read_escape(t_parse *p, t_sbuf *sb)
{
	char	c;
	char	decoded;

	p->pos++;
	c = peek(p);
	if (c == 'u')
	{
		p->pos++;
		return (read_u_escape(p, sb));
	}
	if (c == '"' || c == '\\')
		decoded = c;
	else if (c == 'n')
		decoded = '\n';
	else if (c == 't')
		decoded = '\t';
	else
		return (fail(p, "unknown escape in a string"));
	p->pos++;
	if (!sbuf_put(sb, decoded))
		return (fail(p, "string too long"));
	return (ERR_OK);
}

/* at a " or ' : a basic or a literal string, one line */
static t_err	read_quoted(t_parse *p, t_sbuf *sb)
{
	char	quote;

	/* 1. three quotes in a row would open a multi-line string */
	quote = peek(p);
	if (peek_at(p, 1) == quote && peek_at(p, 2) == quote)
		return (fail(p, "multi-line strings are not supported"));
	p->pos++;
	/* 2. every character up to the closing quote */
	char	c;
	t_err	e;

	while (1)
	{
		c = peek(p);
		if (c == quote)
		{
			p->pos++;
			return (ERR_OK);
		}
		if (c == '\0' || c == '\n')
			return (fail(p, "string is never closed"));
		if (c == '\\' && quote == '"')
		{
			e = read_escape(p, sb);
			if (e != ERR_OK)
				return (e);
			continue ;
		}
		if ((c >= 0 && c < ' ' && c != '\t') || c == 0x7f)
			return (fail(p, "control character in a string"));
		if (!sbuf_put(sb, c))
			return (fail(p, "string too long"));
		p->pos++;
	}
}

/* a bare or quoted key; dotted keys are caught by the caller */
static t_err	read_key(t_parse *p, t_sbuf *sb)
{
	char	c;

	c = peek(p);
	if (c == '"' || c == '\'')
		return (read_quoted(p, sb));
	if (!is_bare(c))
		return (fail(p, "expected a key"));
	while (is_bare(peek(p)))
	{
		if (!sbuf_put(sb, peek(p)))
			return (fail(p, "key too long"));
		p->pos++;
	}
	return (ERR_OK);
}

/* after a key: no dot, then = and the blanks after it */
static t_err	expect_equals(t_parse *p)
{
	skip_ws(p);
	if (peek(p) == '.')
		return (fail(p, "dotted keys are not supported"));
	if (peek(p) != '=')
		return (fail(p, "expected = after the key"));
	p->pos++;
	skip_ws(p);
	return (ERR_OK);
}

static bool	is_token_end(char c)
{
	return (c == '\0' || c == ' ' || c == '\t' || c == '\r' || c == '\n'
		|| c == ',' || c == ']' || c == '}' || c == '#');
}

/* true, false or a decimal integer; anything else is named */
static t_err	skip_scalar(t_parse *p)
{
	const char	*tok;
	size_t		n;

	/* 1. the token runs to a blank, a comma, a bracket or a comment */
	tok = p->text + p->pos;
	n = 0;
	while (!is_token_end(peek_at(p, n)))
		n++;
	if (n == 0)
		return (fail(p, "expected a value"));
	p->pos += n;
	/* 2. true or false */
	if ((n == 4 && memcmp(tok, "true", 4) == 0)
		|| (n == 5 && memcmp(tok, "false", 5) == 0))
		return (ERR_OK);
	/* 3. an optional sign and digits: an integer, or a float or a date
	** by what follows the digits */
	size_t	start;
	size_t	i;

	start = (tok[0] == '+' || tok[0] == '-');
	i = start;
	while (i < n && is_digit(tok[i]))
		i++;
	if (i == n && i > start)
		return (ERR_OK);
	if (i > start && (tok[i] == ':' || tok[i] == '-'))
		return (fail(p, "dates and times are not supported"));
	if ((i > start && (tok[i] == '.' || tok[i] == 'e' || tok[i] == 'E'))
		|| (n - start == 3 && (memcmp(tok + start, "inf", 3) == 0
				|| memcmp(tok + start, "nan", 3) == 0)))
		return (fail(p, "floats are not supported"));
	return (fail(p, "bad value"));
}

/* at [ : elements may span lines, a trailing comma is fine */
static t_err	skip_array(t_parse *p, uint32_t depth)
{
	p->pos++;
	while (1)
	{
		t_err	e;

		skip_filler(p);
		if (peek(p) == ']')
		{
			p->pos++;
			return (ERR_OK);
		}
		if (p->pos >= p->len)
			return (fail(p, "the array is never closed"));
		e = skip_value(p, depth + 1);
		if (e != ERR_OK)
			return (e);
		skip_filler(p);
		if (peek(p) == ',')
			p->pos++;
		else if (peek(p) != ']')
			return (fail(p, "expected , or ] in the array"));
	}
}

/* Walks an inline table's entries. Called right after the { (first) or
** after an entry. more is true when a key comes next; false once the }
** is read. An inline table is one line. */
static t_err	table_next(t_parse *p, bool first, bool *more)
{
	char	c;

	*more = false;
	skip_ws(p);
	c = peek(p);
	if (!first && c == ',')
	{
		p->pos++;
		skip_ws(p);
		c = peek(p);
		if (c == '}')
			return (fail(p, "a trailing comma is not allowed in { }"));
	}
	else if (!first && c != '}')
		return (fail(p, "expected , or } (an inline table is one line)"));
	if (c == '}')
		p->pos++;
	else if (c == '\0' || c == '\n')
		return (fail(p, "an inline table must close on its own line"));
	else
		*more = true;
	return (ERR_OK);
}

/* Is key already set in the scope that began at `scope`? Reads the
** entries from there up to key_pos again: the text parsed once, so it
** parses again. */
static bool	key_seen(const t_parse *p, size_t scope, size_t key_pos,
			const char *key)
{
	t_parse	q;

	q = *p;
	q.pos = scope;
	while (1)
	{
		skip_filler(&q);
		while (peek(&q) == ',')
		{
			q.pos++;
			skip_filler(&q);
		}
		if (q.pos >= key_pos)
			return (false);
		/* one earlier entry */
		char	prev[PATH_MAX_LEN];
		t_sbuf	sb;
		t_err	e;

		sb = sbuf_init(prev, sizeof(prev));
		e = read_key(&q, &sb);
		if (e == ERR_OK)
			e = expect_equals(&q);
		if (e == ERR_OK)
			e = skip_value(&q, 0);
		assert(e == ERR_OK && "text that parsed once no longer parses");
		if (e != ERR_OK)
			return (false);
		if (strcmp(prev, key) == 0)
			return (true);
	}
}

/* a key and its =; key gets the name; a name used twice in the scope is
** an error */
static t_err	read_entry_head(t_parse *p, size_t scope, char *key)
{
	size_t	key_pos;

	/* 1. the name */
	t_sbuf	sb;
	t_err	e;

	key_pos = p->pos;
	sb = sbuf_init(key, PATH_MAX_LEN);
	e = read_key(p, &sb);
	if (e != ERR_OK)
		return (e);
	/* 2. not one the scope has */
	if (key_seen(p, scope, key_pos, key))
		return (fail_key(p, key, "is set twice"));
	/* 3. the = */
	return (expect_equals(p));
}

/* at { : an inline table whose values are only checked */
static t_err	skip_inline_table(t_parse *p, uint32_t depth)
{
	size_t	scope;
	bool	first;

	p->pos++;
	scope = p->pos;
	first = true;
	while (1)
	{
		/* 1. the next key, or the end */
		bool	more;
		char	key[PATH_MAX_LEN];
		t_err	e;

		e = table_next(p, first, &more);
		if (e != ERR_OK)
			return (e);
		if (!more)
			return (ERR_OK);
		first = false;
		/* 2. its name and its value */
		e = read_entry_head(p, scope, key);
		if (e != ERR_OK)
			return (e);
		e = skip_value(p, depth + 1);
		if (e != ERR_OK)
			return (e);
	}
}

/* one value of any form in the subset, kept nowhere */
static t_err	skip_value(t_parse *p, uint32_t depth)
{
	char	c;

	/* 1. a string: checked, kept nowhere */
	t_sbuf	sb;

	c = peek(p);
	if (c == '"' || c == '\'')
	{
		sb = sbuf_init(NULL, 0);
		return (read_quoted(p, &sb));
	}
	/* 2. a scalar, or an array or inline table, which may nest */
	if (c != '[' && c != '{')
		return (skip_scalar(p));
	if (depth >= NEST_MAX)
		return (fail(p, "arrays and tables nested too deeply"));
	if (c == '[')
		return (skip_array(p, depth));
	return (skip_inline_table(p, depth));
}

/* the string value of a known key, decoded into name; what says what the
** key needs */
static t_err	read_name(t_parse *p, const char *key, const char *what,
			t_sbuf *sb)
{
	if (peek(p) != '"' && peek(p) != '\'')
		return (fail_key(p, key, what));
	return (read_quoted(p, sb));
}

/* a string value naming an accent */
static t_err	read_accent(t_parse *p, const char *key, t_accent *out)
{
	char		name[NAME_MAX_LEN];
	t_sbuf		sb;
	t_err		e;
	const char	*what;

	what = "needs an accent name: red, green, yellow, blue, magenta or cyan";
	sb = sbuf_init(name, sizeof(name));
	e = read_name(p, key, what, &sb);
	if (e != ERR_OK)
		return (e);
	if (!scheme_accent(name, out))
		return (fail_key(p, key, what));
	return (ERR_OK);
}

/* kde_side and claude_side: "light" or "dark" */
static t_err	read_side(t_parse *p, const char *key, t_side *out)
{
	char		name[NAME_MAX_LEN];
	t_sbuf		sb;
	t_err		e;
	const char	*what;

	what = "must be \"light\" or \"dark\"";
	sb = sbuf_init(name, sizeof(name));
	e = read_name(p, key, what, &sb);
	if (e != ERR_OK)
		return (e);
	if (strcmp(name, "light") == 0)
		*out = SIDE_LIGHT;
	else if (strcmp(name, "dark") == 0)
		*out = SIDE_DARK;
	else
		return (fail_key(p, key, what));
	return (ERR_OK);
}

/* claude_accounts = { "<dir>" = "<accent>", ... }: replaces the default
** account; {} is no account */
static t_err	read_accounts(t_parse *p)
{
	t_config	*cfg;
	size_t		scope;
	bool		first;

	/* 1. an inline table */
	if (peek(p) != '{')
		return (fail_key(p, "claude_accounts", "must be a { \"dir\" = "
				"\"accent\" } table"));
	p->pos++;
	scope = p->pos;
	cfg = p->out;
	memset(cfg->account, 0, sizeof(cfg->account));
	cfg->naccounts = 0;
	p->accounts_set = true;
	first = true;
	/* 2. one account per entry, in order */
	while (1)
	{
		bool		more;
		char		dir[PATH_MAX_LEN];
		t_account	*acc;
		t_err		e;

		e = table_next(p, first, &more);
		if (e != ERR_OK || !more)
			return (e);
		first = false;
		e = read_entry_head(p, scope, dir);
		if (e != ERR_OK)
			return (e);
		if (cfg->naccounts >= ACCOUNTS_MAX)
		{
			text_putf(p->err, "config.toml:%u: \"claude_accounts\" has "
				"more than %d accounts", p->line, ACCOUNTS_MAX);
			return (ERR_BAD_INPUT);
		}
		acc = &cfg->account[cfg->naccounts];
		strcpy(acc->dir, dir);
		e = read_accent(p, "claude_accounts", &acc->colour);
		if (e != ERR_OK)
			return (e);
		cfg->naccounts++;
	}
}

/* the value after key =: a known key at the top level is taken, any other
** is only checked */
static t_err	read_value_of(t_parse *p, const char *key)
{
	if (p->in_table)
		return (skip_value(p, 0));
	if (strcmp(key, "accent") == 0)
		return (read_accent(p, key, &p->out->accent));
	if (strcmp(key, "kde_side") == 0)
		return (read_side(p, key, &p->out->kde_side));
	if (strcmp(key, "claude_side") == 0)
		return (read_side(p, key, &p->out->claude_side));
	if (strcmp(key, "claude_accounts") == 0)
		return (read_accounts(p));
	return (skip_value(p, 0));
}

/* at [ : [table] or [[array of tables]]; a new scope for keys */
static t_err	parse_header(t_parse *p)
{
	bool	is_array;
	t_err	e;

	/* 1. [ or [[ and the name, which is only checked */
	t_sbuf	sb;

	is_array = (peek_at(p, 1) == '[');
	p->pos++;
	if (is_array)
		p->pos++;
	skip_ws(p);
	sb = sbuf_init(NULL, 0);
	e = read_key(p, &sb);
	if (e != ERR_OK)
		return (e);
	/* 2. ] or ]] and the end of the line */
	skip_ws(p);
	if (peek(p) == '.')
		return (fail(p, "dotted keys are not supported"));
	if (peek(p) != ']')
		return (fail(p, "expected ] to close the table header"));
	p->pos++;
	if (is_array && peek(p) != ']')
		return (fail(p, "expected ]] to close the table header"));
	if (is_array)
		p->pos++;
	e = end_of_line(p);
	if (e != ERR_OK)
		return (e);
	/* 3. a new scope for keys; known keys no longer count */
	p->scope = p->pos;
	p->in_table = true;
	return (ERR_OK);
}

/* key = value, then the end of the line */
static t_err	parse_statement(t_parse *p)
{
	char	key[PATH_MAX_LEN];
	t_err	e;

	e = read_entry_head(p, p->scope, key);
	if (e != ERR_OK)
		return (e);
	e = read_value_of(p, key);
	if (e != ERR_OK)
		return (e);
	return (end_of_line(p));
}

/* the whole text is under 1 MiB and has no NUL */
static t_err	check_text(t_parse *p)
{
	const char	*nul;

	if (p->len > CONFIG_MAX_LEN)
		return (fail(p, "the config is over 1 MiB"));
	if (p->len == 0)
		return (ERR_OK);
	nul = memchr(p->text, '\0', p->len);
	if (nul == NULL)
		return (ERR_OK);
	/* the error names the line the NUL is on */
	size_t	i;

	for (i = 0; i < (size_t)(nul - p->text); i++)
	{
		if (p->text[i] == '\n')
			p->line++;
	}
	return (fail(p, "a NUL byte is not allowed"));
}

static t_err	parse_all(t_parse *p)
{
	t_err	e;

	e = check_text(p);
	if (e != ERR_OK)
		return (e);
	while (1)
	{
		skip_filler(p);
		if (p->pos >= p->len)
			return (ERR_OK);
		if (peek(p) == '[')
			e = parse_header(p);
		else
			e = parse_statement(p);
		if (e != ERR_OK)
			return (e);
	}
}

t_err	config_parse(const char *text, size_t len, t_config *out, t_text *err)
{
	t_parse	p;
	t_err	e;

	config_defaults(out);
	p = (t_parse){.text = text, .len = len, .line = 1, .out = out,
		.err = err};
	e = parse_all(&p);
	if (e != ERR_OK)
	{
		config_defaults(out);
		return (e);
	}
	if (!p.accounts_set)
		out->account[0].colour = out->accent;
	return (ERR_OK);
}
