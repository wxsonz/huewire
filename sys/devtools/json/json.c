/* sys/devtools/json/json.c: a small JSON walker: strings with escapes,
** and a skip for every other value. Reads /json/list and a reply.
** sys/devtools/json/CONTRACT.md */
#include "json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the text being read, and where we are in it */
typedef struct s_json
{
	const char	*s;
	size_t		n;
	size_t		pos;
}	t_json;

/* a decoded string goes here; fit is cleared when it didn't all fit */
typedef struct s_out
{
	char	*buf;
	size_t	cap;
	size_t	len;
	bool	fit;
}	t_out;

/* reads the value that follows key; false when the text isn't JSON */
typedef bool	(*t_member)(t_json *j, const char *key, int depth, void *ctx);

static bool	skip_value(t_json *j, int depth);

static void	skip_space(t_json *j)
{
	while (j->pos < j->n && (j->s[j->pos] == ' ' || j->s[j->pos] == '\t'
			|| j->s[j->pos] == '\r' || j->s[j->pos] == '\n'))
		j->pos++;
}

/* the next byte, or 0 at the end (a NUL byte in the text is never valid) */
static char	peek(const t_json *j)
{
	if (j->pos < j->n)
		return (j->s[j->pos]);
	return ('\0');
}

static void	out_put(t_out *o, char c)
{
	if (o->len + 1 < o->cap)
	{
		o->buf[o->len] = c;
		o->len++;
	}
	else
		o->fit = false;
}

/* one code point as UTF-8 */
static void	out_put_cp(t_out *o, uint32_t cp)
{
	if (cp < 0x80)
		out_put(o, (char)cp);
	else if (cp < 0x800)
	{
		out_put(o, (char)(0xc0 | (cp >> 6)));
		out_put(o, (char)(0x80 | (cp & 0x3f)));
	}
	else if (cp < 0x10000)
	{
		out_put(o, (char)(0xe0 | (cp >> 12)));
		out_put(o, (char)(0x80 | ((cp >> 6) & 0x3f)));
		out_put(o, (char)(0x80 | (cp & 0x3f)));
	}
	else
	{
		out_put(o, (char)(0xf0 | (cp >> 18)));
		out_put(o, (char)(0x80 | ((cp >> 12) & 0x3f)));
		out_put(o, (char)(0x80 | ((cp >> 6) & 0x3f)));
		out_put(o, (char)(0x80 | (cp & 0x3f)));
	}
}

/* four hex digits at j->pos into *v; false when they aren't */
static bool	read_hex4(t_json *j, uint32_t *v)
{
	size_t	i;
	char	c;

	if (j->pos + 4 > j->n)
		return (false);
	*v = 0;
	for (i = 0; i < 4; i++)
	{
		c = j->s[j->pos + i];
		*v <<= 4;
		if (c >= '0' && c <= '9')
			*v |= (uint32_t)(c - '0');
		else if (c >= 'a' && c <= 'f')
			*v |= (uint32_t)(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			*v |= (uint32_t)(c - 'A' + 10);
		else
			return (false);
	}
	j->pos += 4;
	return (true);
}

/* a \uXXXX that follows a high surrogate, when it is a low one: j moves
** past it and *cp becomes the pair's code point */
static void	join_surrogates(t_json *j, uint32_t *cp)
{
	t_json		next;
	uint32_t	low;

	next = *j;
	if (next.pos + 6 > next.n || next.s[next.pos] != '\\'
		|| next.s[next.pos + 1] != 'u')
		return ;
	next.pos += 2;
	if (!read_hex4(&next, &low) || low < 0xdc00 || low >= 0xe000)
		return ;
	*cp = 0x10000 + ((*cp - 0xd800) << 10) + (low - 0xdc00);
	*j = next;
}

/* the escape after a backslash: \X or \uXXXX */
static bool	read_escape(t_json *j, t_out *o)
{
	static const char	PLAIN[] = "\"\\/bfnrt";
	static const char	VALUE[] = "\"\\/\b\f\n\r\t";
	const char			*at;
	char				c;
	uint32_t			cp;

	c = peek(j);
	j->pos++;
	if (c == 'u')
	{
		if (!read_hex4(j, &cp))
			return (false);
		if (cp >= 0xd800 && cp < 0xdc00)
			join_surrogates(j, &cp);
		out_put_cp(o, cp);
		return (true);
	}
	at = strchr(PLAIN, c);
	if (c == '\0' || at == NULL)
		return (false);
	out_put(o, VALUE[at - PLAIN]);
	return (true);
}

/* reads the string at j->pos (its opening quote included) into o; false
** when it is not a well-formed JSON string */
static bool	read_string(t_json *j, t_out *o)
{
	char	c;

	/* 1. the quote, then each byte up to the closing quote */
	if (peek(j) != '"')
		return (false);
	j->pos++;
	o->len = 0;
	o->fit = true;
	while (j->pos < j->n)
	{
		c = j->s[j->pos];
		j->pos++;
		if (c == '"')
		{
			if (o->cap > 0)
				o->buf[o->len] = '\0';
			return (true);
		}
		if ((unsigned char)c < 0x20)
			return (false);
		if (c != '\\')
			out_put(o, c);
		else if (!read_escape(j, o))
			return (false);
	}
	return (false);
}

/* a string into buf; *fit says a string was there and fit. Another kind
** of value is skipped (buf then holds ""). */
static bool	read_text_field(t_json *j, char *buf, size_t cap, bool *fit)
{
	t_out	o;

	buf[0] = '\0';
	*fit = false;
	if (peek(j) != '"')
		return (skip_value(j, 1));
	o.buf = buf;
	o.cap = cap;
	if (!read_string(j, &o))
		return (false);
	*fit = o.fit;
	return (true);
}

/* a number token into *v (the value is 0 when the token is too long) */
static bool	read_number(t_json *j, double *v)
{
	char	tok[32];
	size_t	len;
	char	c;

	len = 0;
	*v = 0;
	while (j->pos < j->n)
	{
		c = j->s[j->pos];
		if (!((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.'
				|| c == 'e' || c == 'E'))
			break ;
		if (len < sizeof(tok) - 1)
			tok[len] = c;
		len++;
		j->pos++;
	}
	if (len == 0)
		return (false);
	if (len < sizeof(tok))
	{
		tok[len] = '\0';
		*v = strtod(tok, NULL);
	}
	return (true);
}

static bool	skip_word(t_json *j, const char *word)
{
	size_t	len;

	len = strlen(word);
	if (j->pos + len > j->n || strncmp(j->s + j->pos, word, len) != 0)
		return (false);
	j->pos += len;
	return (true);
}

/* walks the object at j->pos, calling fn with each key before its value */
static bool	object_each(t_json *j, int depth, t_member fn, void *ctx)
{
	char	key[DEVTOOLS_KEY_CAP];
	t_out	o;
	char	c;

	/* 1. the brace; an empty object ends here */
	j->pos++;
	skip_space(j);
	if (peek(j) == '}')
	{
		j->pos++;
		return (true);
	}
	/* 2. each "key": value, then a comma or the closing brace */
	c = ',';
	while (c == ',')
	{
		skip_space(j);
		o.buf = key;
		o.cap = sizeof(key);
		if (!read_string(j, &o))
			return (false);
		if (!o.fit)
			key[0] = '\0';
		skip_space(j);
		if (peek(j) != ':')
			return (false);
		j->pos++;
		skip_space(j);
		if (!fn(j, key, depth, ctx))
			return (false);
		skip_space(j);
		c = peek(j);
		j->pos++;
	}
	return (c == '}');
}

static bool	skip_member(t_json *j, const char *key, int depth, void *ctx)
{
	(void)key;
	(void)ctx;
	return (skip_value(j, depth + 1));
}

static bool	skip_array(t_json *j, int depth)
{
	char	c;

	j->pos++;
	skip_space(j);
	if (peek(j) == ']')
	{
		j->pos++;
		return (true);
	}
	c = ',';
	while (c == ',')
	{
		skip_space(j);
		if (!skip_value(j, depth + 1))
			return (false);
		skip_space(j);
		c = peek(j);
		j->pos++;
	}
	return (c == ']');
}

/* skips one value of any kind; false when it isn't well-formed */
static bool	skip_value(t_json *j, int depth)
{
	char	c;
	t_out	nothing;
	double	v;

	if (depth > DEVTOOLS_JSON_DEPTH_CAP)
		return (false);
	c = peek(j);
	if (c == '"')
	{
		nothing.buf = NULL;
		nothing.cap = 0;
		return (read_string(j, &nothing));
	}
	if (c == '{')
		return (object_each(j, depth, skip_member, NULL));
	if (c == '[')
		return (skip_array(j, depth));
	if (c == 't')
		return (skip_word(j, "true"));
	if (c == 'f')
		return (skip_word(j, "false"));
	if (c == 'n')
		return (skip_word(j, "null"));
	return (read_number(j, &v));
}

/* the fields of one /json/list element that B2 looks at */
typedef struct s_fields
{
	char	type[DEVTOOLS_TYPE_CAP];
	bool	type_fit;
	char	url[DEVTOOLS_URL_CAP];
	bool	url_fit;
	char	ws[DEVTOOLS_PATH_CAP + 64];
	bool	ws_fit;
}	t_fields;

static bool	page_member(t_json *j, const char *key, int depth, void *ctx)
{
	t_fields	*f;

	f = ctx;
	if (strcmp(key, "type") == 0)
		return (read_text_field(j, f->type, sizeof(f->type), &f->type_fit));
	if (strcmp(key, "url") == 0)
		return (read_text_field(j, f->url, sizeof(f->url), &f->url_fit));
	if (strcmp(key, "webSocketDebuggerUrl") == 0)
		return (read_text_field(j, f->ws, sizeof(f->ws), &f->ws_fit));
	return (skip_value(j, depth + 1));
}

/* the path of ws://127.0.0.1:<port>/<path> (or localhost) into path;
** false for any other host or port, or a path that isn't plain */
static bool	ws_path(const char *url, uint16_t port, char *path)
{
	static const char *const	HOST[] = {"127.0.0.1", "localhost"};
	char						head[40];
	size_t						i;
	size_t						len;
	const char					*rest;

	for (i = 0; i < sizeof(HOST) / sizeof(HOST[0]); i++)
	{
		snprintf(head, sizeof(head), "ws://%s:%u", HOST[i], (unsigned)port);
		len = strlen(head);
		if (strncmp(url, head, len) == 0 && url[len] == '/')
			break ;
	}
	if (i == sizeof(HOST) / sizeof(HOST[0]))
		return (false);
	rest = url + len;
	len = strlen(rest);
	if (len >= DEVTOOLS_PATH_CAP)
		return (false);
	/* a space or control byte would end the request line early */
	for (i = 0; i < len; i++)
		if ((unsigned char)rest[i] <= 0x20 || (unsigned char)rest[i] > 0x7e)
			return (false);
	memcpy(path, rest, len + 1);
	return (true);
}

/* 1 when the element is a page B2 wants */
static bool	page_wanted(const t_fields *f, uint16_t port, const char *match,
			char *path)
{
	return (f->type_fit && strcmp(f->type, "page") == 0
		&& f->url_fit && strstr(f->url, match) != NULL
		&& f->ws_fit && ws_path(f->ws, port, path));
}

static bool	read_pages(const char *body, size_t len, const t_want *want,
				t_pagelist *list)
{
	t_json		j;
	t_fields	f;
	char		c;
	bool		valid;
	char		path[DEVTOOLS_PATH_CAP];

	/* 1. the array's bracket; an empty array ends here */
	j.s = body;
	j.n = len;
	j.pos = 0;
	list->count = 0;
	skip_space(&j);
	if (peek(&j) != '[')
		return (false);
	j.pos++;
	skip_space(&j);
	c = ',';
	if (peek(&j) == ']')
	{
		j.pos++;
		c = ']';
	}
	/* 2. each element: an object is read, anything else skipped */
	while (c == ',')
	{
		skip_space(&j);
		f.type_fit = false;
		f.url_fit = false;
		f.ws_fit = false;
		if (peek(&j) == '{')
			valid = object_each(&j, 1, page_member, &f);
		else
			valid = skip_value(&j, 1);
		if (!valid)
			return (false);
		if (list->count < DEVTOOLS_PAGES_CAP
			&& page_wanted(&f, want->port, want->match, path))
		{
			list->page[list->count].port = want->port;
			memcpy(list->page[list->count].path, path, strlen(path) + 1);
			list->count++;
		}
		skip_space(&j);
		c = peek(&j);
		j.pos++;
	}
	/* 3. the closing bracket, and nothing after it */
	skip_space(&j);
	return (c == ']' && j.pos == j.n);
}

bool	devtools_json_pages(const char *body, size_t len, const t_want *want,
			t_pagelist *list)
{
	bool	valid;

	valid = read_pages(body, len, want, list);
	if (!valid)
		list->count = 0;
	return (valid);
}

/* what a reply says; written by reply_member */
typedef struct s_reply
{
	bool	ours;
	bool	ok;
}	t_reply;

static bool	reply_member(t_json *j, const char *key, int depth, void *ctx)
{
	t_reply	*r;
	double	v;
	char	text[4];
	bool	fit;

	r = ctx;
	if (depth == 0 && strcmp(key, "id") == 0)
	{
		r->ours = false;
		if (peek(j) != '-' && (peek(j) < '0' || peek(j) > '9'))
			return (skip_value(j, 1));
		if (!read_number(j, &v))
			return (false);
		r->ours = (v == 1.0);
		return (true);
	}
	if (depth < 2 && strcmp(key, "result") == 0 && peek(j) == '{')
		return (object_each(j, depth + 1, reply_member, ctx));
	if (depth == 2 && strcmp(key, "value") == 0)
	{
		if (!read_text_field(j, text, sizeof(text), &fit))
			return (false);
		r->ok = (fit && strcmp(text, "ok") == 0);
		return (true);
	}
	return (skip_value(j, depth + 1));
}

bool	devtools_json_reply(const char *text, size_t len, bool *ours,
			bool *ok)
{
	t_json	j;
	t_reply	r;
	bool	valid;

	j.s = text;
	j.n = len;
	j.pos = 0;
	r.ours = false;
	r.ok = false;
	skip_space(&j);
	if (peek(&j) == '{')
		valid = object_each(&j, 0, reply_member, &r);
	else
		valid = skip_value(&j, 0);
	skip_space(&j);
	*ours = r.ours;
	*ok = r.ok;
	return (valid && j.pos == j.n);
}
