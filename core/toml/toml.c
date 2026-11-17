/* core/toml/toml.c: TOML-subset text, one callback per value.
** core/toml/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "toml.h"
#include "../text/text.h"

# define TOML_MAX_LEN (1024 * 1024)
# define NEST_MAX 16
# define KEYS_MAX 256
# define KEYS_SLOTS 512
# define STR_MAX PATH_MAX_LEN

/* the keys one table or inline table has so far: where each was read, so a
** repeat is found without parsing again, and a hash of each. slot is an
** open-addressing index over them (0 free, else key number + 1), so a
** key is compared with the few that share its slot, not with all. */
typedef struct s_keys
{
	uint32_t	count;
	uint32_t	off[KEYS_MAX];
	uint64_t	hash[KEYS_MAX];
	uint16_t	slot[KEYS_SLOTS];
}	t_keys;

/* the reader: the text, where it is, and the buffers every name and
** string is decoded into. keys[0] is the scope of the current [table];
** keys[d + 1] is that of an inline table at depth d. key[d] holds the key
** being read at depth d, and stays valid while the values under it are
** called back. */
typedef struct s_toml
{
	const char		*text;
	size_t			len;
	size_t			pos;
	uint32_t		line;
	uint32_t		header;
	const t_toml_cb	*cb;
	t_text			*err;
	t_keys			keys[NEST_MAX + 1];
	char			table[STR_MAX];
	char			key[NEST_MAX + 1][STR_MAX];
	char			str[STR_MAX];
	char			prev[STR_MAX];
}	t_toml;

/* a string being decoded into data (STR_MAX bytes) */
typedef struct s_sbuf
{
	char	*data;
	size_t	len;
}	t_sbuf;

static t_err	read_value(t_toml *t, const char *key, const char *parent,
					uint32_t depth);

/* every error is one line: config.toml:<line>: <what> */
static t_err	fail(const t_toml *t, const char *what)
{
	text_putf(t->err, "config.toml:%u: %s", t->line, what);
	return (ERR_BAD_INPUT);
}

/* the character `ahead` bytes on, or NUL at the end (the text has no NUL) */
static char	peek_at(const t_toml *t, size_t ahead)
{
	if (t->pos + ahead >= t->len)
		return ('\0');
	return (t->text[t->pos + ahead]);
}

static char	peek(const t_toml *t)
{
	if (t->pos >= t->len)
		return ('\0');
	return (t->text[t->pos]);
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

static void	skip_ws(t_toml *t)
{
	while (t->pos < t->len && (t->text[t->pos] == ' '
			|| t->text[t->pos] == '\t' || t->text[t->pos] == '\r'))
		t->pos++;
}

/* a # comment runs to the end of the line; the newline stays */
static void	skip_comment(t_toml *t)
{
	const char	*nl;

	if (peek(t) != '#')
		return ;
	nl = memchr(t->text + t->pos, '\n', t->len - t->pos);
	if (nl == NULL)
		t->pos = t->len;
	else
		t->pos = (size_t)(nl - t->text);
}

/* blanks, comments and newlines: what lies between statements. Returns
** the character after them, the one it stopped at (NUL at the end). */
static char	skip_filler(t_toml *t)
{
	char	c;

	while (1)
	{
		c = peek(t);
		if (c == '\n')
		{
			t->pos++;
			t->line++;
		}
		else if (c == ' ' || c == '\t' || c == '\r')
			t->pos++;
		else if (c == '#')
			skip_comment(t);
		else
			return (c);
	}
}

/* after a statement: only a comment may follow, then the newline */
static t_err	end_of_line(t_toml *t)
{
	skip_ws(t);
	skip_comment(t);
	if (peek(t) == '\n')
	{
		t->pos++;
		t->line++;
		return (ERR_OK);
	}
	if (t->pos < t->len)
		return (fail(t, "unexpected text at the end of the line"));
	return (ERR_OK);
}

static t_sbuf	sbuf_init(char *data)
{
	t_sbuf	sb;

	sb.data = data;
	sb.len = 0;
	data[0] = '\0';
	return (sb);
}

/* false when c doesn't fit; the data stays NUL-terminated */
static bool	sbuf_put(t_sbuf *sb, char c)
{
	if (sb->len + 1 >= STR_MAX)
		return (false);
	sb->data[sb->len] = c;
	sb->len++;
	sb->data[sb->len] = '\0';
	return (true);
}

/* cp is below 0x10000: one to three bytes */
static bool	sbuf_put_utf8(t_sbuf *sb, uint32_t cp)
{
	if (cp < 0x80)
		return (sbuf_put(sb, (char)cp));
	if (cp < 0x800)
		return (sbuf_put(sb, (char)(0xc0 | (cp >> 6)))
			&& sbuf_put(sb, (char)(0x80 | (cp & 0x3f))));
	return (sbuf_put(sb, (char)(0xe0 | (cp >> 12)))
		&& sbuf_put(sb, (char)(0x80 | ((cp >> 6) & 0x3f)))
		&& sbuf_put(sb, (char)(0x80 | (cp & 0x3f))));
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
static t_err	read_u_escape(t_toml *t, t_sbuf *sb)
{
	uint32_t	cp;

	/* 1. four hex digits */
	uint32_t	i;
	int32_t		digit;

	cp = 0;
	for (i = 0; i < 4; i++)
	{
		digit = hex_value(peek(t));
		if (digit < 0)
			return (fail(t, "\\u needs four hex digits"));
		cp = cp * 16 + (uint32_t)digit;
		t->pos++;
	}
	/* 2. a NUL would end the C string; a surrogate is not a character */
	if (cp == 0 || (cp >= 0xd800 && cp <= 0xdfff))
		return (fail(t, "\\u is not a character this config can hold"));
	/* 3. keep it */
	if (!sbuf_put_utf8(sb, cp))
		return (fail(t, "string too long"));
	return (ERR_OK);
}

/* at a backslash in a basic string: \" \\ \n \t \uXXXX */
static t_err	read_escape(t_toml *t, t_sbuf *sb)
{
	char	c;
	char	decoded;

	t->pos++;
	c = peek(t);
	if (c == 'u')
	{
		t->pos++;
		return (read_u_escape(t, sb));
	}
	if (c == '"' || c == '\\')
		decoded = c;
	else if (c == 'n')
		decoded = '\n';
	else if (c == 't')
		decoded = '\t';
	else
		return (fail(t, "unknown escape in a string"));
	t->pos++;
	if (!sbuf_put(sb, decoded))
		return (fail(t, "string too long"));
	return (ERR_OK);
}

/* at a " or ' : a basic or a literal string, one line */
static t_err	read_quoted(t_toml *t, t_sbuf *sb)
{
	char	quote;

	/* 1. three quotes in a row would open a multi-line string */
	quote = peek(t);
	if (peek_at(t, 1) == quote && peek_at(t, 2) == quote)
		return (fail(t, "multi-line strings are not supported"));
	t->pos++;
	/* 2. every character up to the closing quote */
	char	c;
	t_err	e;

	while (1)
	{
		c = peek(t);
		if (c == quote)
		{
			t->pos++;
			return (ERR_OK);
		}
		if (c == '\0' || c == '\n')
			return (fail(t, "string is never closed"));
		if (c == '\\' && quote == '"')
		{
			e = read_escape(t, sb);
			if (e != ERR_OK)
				return (e);
			continue ;
		}
		if ((c >= 0 && c < ' ' && c != '\t') || c == 0x7f)
			return (fail(t, "control character in a string"));
		if (!sbuf_put(sb, c))
			return (fail(t, "string too long"));
		t->pos++;
	}
}

/* a bare or quoted key; dotted keys are caught by the caller */
static t_err	read_key(t_toml *t, t_sbuf *sb)
{
	char	c;

	c = peek(t);
	if (c == '"' || c == '\'')
		return (read_quoted(t, sb));
	if (!is_bare(c))
		return (fail(t, "expected a key"));
	while (is_bare(peek(t)))
	{
		if (!sbuf_put(sb, peek(t)))
			return (fail(t, "key too long"));
		t->pos++;
	}
	return (ERR_OK);
}

/* after a key: no dot, then = and the blanks after it */
static t_err	expect_equals(t_toml *t)
{
	skip_ws(t);
	if (peek(t) == '.')
		return (fail(t, "dotted keys are not supported"));
	if (peek(t) != '=')
		return (fail(t, "expected = after the key"));
	t->pos++;
	skip_ws(t);
	return (ERR_OK);
}

/* FNV-1a over the decoded key, so "a" and "\"a\"" hash alike */
static uint64_t	hash_key(const char *key)
{
	uint64_t	hash;

	hash = 14695981039346656037ULL;
	while (*key != '\0')
	{
		hash ^= (uint8_t)*key;
		hash *= 1099511628211ULL;
		key++;
	}
	return (hash);
}

/* Is the key read at `off` the same as `key`? Decodes just that key again
** (into t->prev), and only for a key whose hash matched. */
static bool	key_is_at(t_toml *t, uint32_t off, const char *key)
{
	size_t	saved;
	t_sbuf	sb;
	t_err	e;

	saved = t->pos;
	t->pos = off;
	sb = sbuf_init(t->prev);
	e = read_key(t, &sb);
	assert(e == ERR_OK && "a key that read once no longer reads");
	t->pos = saved;
	if (e != ERR_OK)
		return (false);
	return (strcmp(t->prev, key) == 0);
}

/* an empty scope: no keys, every slot free */
static void	keys_reset(t_keys *keys)
{
	keys->count = 0;
	memset(keys->slot, 0, sizeof(keys->slot));
}

/* Records the key just read (it began at key_pos) in its scope. Fails
** when the scope is full or already has it. */
static t_err	add_key(t_toml *t, t_keys *keys, size_t key_pos,
					const char *key)
{
	uint64_t	hash;
	uint32_t	slot;

	/* 1. room for one more */
	if (keys->count >= KEYS_MAX)
		return (fail(t, "more than 256 keys in one table"));
	/* 2. from the key's own slot to a free one, each taken slot holds a
	** key that may be this one (there are twice as many slots as keys) */
	hash = hash_key(key);
	slot = (uint32_t)((hash ^ (hash >> 32)) % KEYS_SLOTS);
	while (keys->slot[slot] != 0)
	{
		uint32_t	other;

		other = keys->slot[slot] - 1u;
		if (keys->hash[other] == hash
			&& key_is_at(t, keys->off[other], key))
		{
			text_putf(t->err, "config.toml:%u: ", t->line);
			text_put_json(t->err, key);
			text_put(t->err, " is set twice");
			return (ERR_BAD_INPUT);
		}
		slot = (slot + 1) % KEYS_SLOTS;
	}
	/* 3. keep where it was read, and take the free slot */
	keys->off[keys->count] = (uint32_t)key_pos;
	keys->hash[keys->count] = hash;
	keys->count++;
	keys->slot[slot] = (uint16_t)keys->count;
	return (ERR_OK);
}

/* a key (decoded into name), its place in the scope, and its = */
static t_err	read_entry_head(t_toml *t, t_keys *keys, char *name)
{
	size_t	key_pos;
	t_err	e;

	/* 1. the name */
	t_sbuf	sb;

	key_pos = t->pos;
	sb = sbuf_init(name);
	e = read_key(t, &sb);
	if (e != ERR_OK)
		return (e);
	/* 2. not one the scope has */
	e = add_key(t, keys, key_pos, name);
	if (e != ERR_OK)
		return (e);
	/* 3. the = */
	return (expect_equals(t));
}

static t_err	emit(const t_toml *t, const t_toml_item *item)
{
	return (t->cb->fn(t->cb->ctx, item));
}

static bool	is_token_end(char c)
{
	return (c == '\0' || c == ' ' || c == '\t' || c == '\r' || c == '\n'
		|| c == ',' || c == ']' || c == '}' || c == '#');
}

/* the token is an optional sign and n digits: an int64_t or an error */
static t_err	read_int(t_toml *t, t_toml_item *item, const char *tok,
					size_t n)
{
	uint64_t	limit;
	uint64_t	mag;
	bool		neg;

	/* 1. the largest magnitude: one more for a minus sign */
	neg = (tok[0] == '-');
	limit = (uint64_t)INT64_MAX + neg;
	/* 2. the digits, refusing any that pass the limit */
	size_t		i;
	uint64_t	digit;

	mag = 0;
	for (i = (tok[0] == '+' || neg); i < n; i++)
	{
		digit = (uint64_t)(tok[i] - '0');
		if (mag > (limit - digit) / 10)
			return (fail(t, "integer out of range"));
		mag = mag * 10 + digit;
	}
	/* 3. the value; -2^63 has no positive twin to negate */
	item->kind = TOML_INT;
	if (!neg)
		item->num = (int64_t)mag;
	else if (mag == limit)
		item->num = INT64_MIN;
	else
		item->num = -(int64_t)mag;
	return (emit(t, item));
}

/* true, false or a decimal integer; anything else is named */
static t_err	read_scalar(t_toml *t, t_toml_item *item)
{
	const char	*tok;
	size_t		n;

	/* 1. the token runs to a blank, a comma, a bracket, a comment or the
	** end of the text */
	size_t	avail;

	tok = t->text + t->pos;
	avail = t->len - t->pos;
	n = 0;
	while (n < avail && !is_token_end(tok[n]))
		n++;
	if (n == 0)
		return (fail(t, "expected a value"));
	t->pos += n;
	/* 2. true or false */
	if ((n == 4 && memcmp(tok, "true", 4) == 0)
		|| (n == 5 && memcmp(tok, "false", 5) == 0))
	{
		item->kind = TOML_BOOL;
		item->boolean = (n == 4);
		return (emit(t, item));
	}
	/* 3. an optional sign and digits: an integer, or a float or a date
	** by what follows the digits */
	size_t	start;
	size_t	i;

	start = (tok[0] == '+' || tok[0] == '-');
	i = start;
	while (i < n && is_digit(tok[i]))
		i++;
	if (i == n && i > start)
		return (read_int(t, item, tok, n));
	if (i > start && (tok[i] == ':' || tok[i] == '-'))
		return (fail(t, "dates and times are not supported"));
	if ((i > start && (tok[i] == '.' || tok[i] == 'e' || tok[i] == 'E'))
		|| (n - start == 3 && (memcmp(tok + start, "inf", 3) == 0
				|| memcmp(tok + start, "nan", 3) == 0)))
		return (fail(t, "floats are not supported"));
	return (fail(t, "bad value"));
}

/* at [ : the elements, each a value under the array's key. They may span
** lines; a trailing comma is fine. */
static t_err	read_array(t_toml *t, const char *key, const char *parent,
					uint32_t depth)
{
	t->pos++;
	while (1)
	{
		char	c;
		t_err	e;

		c = skip_filler(t);
		if (c == ']')
		{
			t->pos++;
			return (ERR_OK);
		}
		if (t->pos >= t->len)
			return (fail(t, "the array is never closed"));
		e = read_value(t, key, parent, depth + 1);
		if (e != ERR_OK)
			return (e);
		c = skip_filler(t);
		if (c == ',')
			t->pos++;
		else if (c != ']')
			return (fail(t, "expected , or ] in the array"));
	}
}

/* Walks an inline table's entries. Called right after the { (first) or
** after an entry. more is true when a key comes next; false once the }
** is read. An inline table is one line. */
static t_err	table_next(t_toml *t, bool first, bool *more)
{
	char	c;

	*more = false;
	skip_ws(t);
	c = peek(t);
	if (!first && c == ',')
	{
		t->pos++;
		skip_ws(t);
		c = peek(t);
		if (c == '}')
			return (fail(t, "a trailing comma is not allowed in { }"));
	}
	else if (!first && c != '}')
		return (fail(t, "expected , or } (an inline table is one line)"));
	if (c == '}')
		t->pos++;
	else if (c == '\0' || c == '\n')
		return (fail(t, "an inline table must close on its own line"));
	else
		*more = true;
	return (ERR_OK);
}

/* at { : the entries, each a key and a value whose parent is the table's
** key. The table's keys are the scope keys[depth + 1]. */
static t_err	read_table(t_toml *t, const char *key, uint32_t depth)
{
	t_keys	*keys;
	bool	first;

	t->pos++;
	keys = &t->keys[depth + 1];
	keys_reset(keys);
	first = true;
	while (1)
	{
		bool	more;
		char	*name;
		t_err	e;

		/* 1. the next key, or the end */
		e = table_next(t, first, &more);
		if (e != ERR_OK || !more)
			return (e);
		first = false;
		/* 2. its name and its value */
		name = t->key[depth + 1];
		e = read_entry_head(t, keys, name);
		if (e != ERR_OK)
			return (e);
		e = read_value(t, name, key, depth + 1);
		if (e != ERR_OK)
			return (e);
	}
}

/* one value of any form in the subset, called back under key (an entry
** of the inline table `parent`, or NULL). depth is 0 for the value of a
** statement and one more for each array or inline table it is inside. */
static t_err	read_value(t_toml *t, const char *key, const char *parent,
					uint32_t depth)
{
	t_toml_item	item;
	char		c;
	t_err		e;

	/* 1. what every kind of value shares */
	item = (t_toml_item){.table = t->table, .key = key, .parent = parent,
		.kind = TOML_STRING, .str = "", .line = t->line, .header = t->header};
	/* 2. a string, decoded into t->str, or a true, false or integer */
	t_sbuf	sb;

	c = peek(t);
	if (c == '"' || c == '\'')
	{
		sb = sbuf_init(t->str);
		e = read_quoted(t, &sb);
		if (e != ERR_OK)
			return (e);
		item.str = t->str;
		return (emit(t, &item));
	}
	if (c != '[' && c != '{')
		return (read_scalar(t, &item));
	/* 3. an array or an inline table: called back, then what is in it */
	if (depth >= NEST_MAX)
		return (fail(t, "arrays and tables nested too deeply"));
	item.kind = TOML_TABLE;
	if (c == '[')
		item.kind = TOML_ARRAY;
	e = emit(t, &item);
	if (e != ERR_OK)
		return (e);
	if (c == '[')
		return (read_array(t, key, parent, depth));
	return (read_table(t, key, depth));
}

/* at [ : [table] or [[array of tables]]; a new scope for keys */
static t_err	read_header(t_toml *t)
{
	bool	is_array;
	t_err	e;

	/* 1. [ or [[ and the name */
	t_sbuf	sb;

	is_array = (peek_at(t, 1) == '[');
	t->pos++;
	if (is_array)
		t->pos++;
	skip_ws(t);
	sb = sbuf_init(t->table);
	e = read_key(t, &sb);
	if (e != ERR_OK)
		return (e);
	/* 2. ] or ]] and the end of the line */
	skip_ws(t);
	if (peek(t) == '.')
		return (fail(t, "dotted keys are not supported"));
	if (peek(t) != ']')
		return (fail(t, "expected ] to close the table header"));
	t->pos++;
	if (is_array && peek(t) != ']')
		return (fail(t, "expected ]] to close the table header"));
	if (is_array)
		t->pos++;
	t->header = t->line;
	e = end_of_line(t);
	if (e != ERR_OK)
		return (e);
	/* 3. a new scope for keys */
	keys_reset(&t->keys[0]);
	return (ERR_OK);
}

/* key = value, then the end of the line */
static t_err	read_statement(t_toml *t)
{
	char	*name;
	t_err	e;

	name = t->key[0];
	e = read_entry_head(t, &t->keys[0], name);
	if (e != ERR_OK)
		return (e);
	e = read_value(t, name, NULL, 0);
	if (e != ERR_OK)
		return (e);
	return (end_of_line(t));
}

/* the whole text is under 1 MiB and has no NUL */
static t_err	check_text(t_toml *t)
{
	const char	*nul;

	if (t->len > TOML_MAX_LEN)
		return (fail(t, "the config is over 1 MiB"));
	if (t->len == 0)
		return (ERR_OK);
	nul = memchr(t->text, '\0', t->len);
	if (nul == NULL)
		return (ERR_OK);
	/* the error names the line the NUL is on */
	size_t	i;

	for (i = 0; i < (size_t)(nul - t->text); i++)
	{
		if (t->text[i] == '\n')
			t->line++;
	}
	return (fail(t, "a NUL byte is not allowed"));
}

t_err	toml_read(const char *text, size_t len, const t_toml_cb *cb,
			t_text *err)
{
	t_toml	t;
	t_err	e;

	/* 1. the reader starts at the top, in no table */
	t.text = text;
	t.len = len;
	t.pos = 0;
	t.line = 1;
	t.header = 0;
	t.cb = cb;
	t.err = err;
	t.table[0] = '\0';
	keys_reset(&t.keys[0]);
	e = check_text(&t);
	if (e != ERR_OK)
		return (e);
	/* 2. one header or statement at a time, to the end */
	while (1)
	{
		skip_filler(&t);
		if (t.pos >= t.len)
			return (ERR_OK);
		if (peek(&t) == '[')
			e = read_header(&t);
		else
			e = read_statement(&t);
		if (e != ERR_OK)
			return (e);
	}
}
