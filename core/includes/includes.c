/* core/includes/includes.c: huewire's include lines in an app's own config
** text. core/includes/CONTRACT.md */
#include <assert.h>
#include <string.h>
#include "includes.h"
#include "../text/text.h"

/* where an app's include lines go when not yet present */
typedef enum e_place
{
	PLACE_END,
	PLACE_TOP,
	PLACE_MAIN
}	t_place;

/* where a matching line counts as active (not in another section) */
typedef enum e_scope
{
	SCOPE_ANY,
	SCOPE_GLOBAL,
	SCOPE_MAIN
}	t_scope;

/* one app's include rule (FLOW-4) */
typedef struct s_rule
{
	t_target			target;
	const char *const	prefix;
	t_place				place;
	t_scope				scope;
	bool				blank_after;
}	t_rule;

/* a non-owning slice of text */
typedef struct s_span
{
	const char	*s;
	size_t		n;
}	t_span;

/* one line scanned from the input: raw covers the line ending too;
** trim drops leading and trailing spaces and tabs around content */
typedef struct s_line
{
	size_t	raw_start;
	size_t	raw_end;
	size_t	content_len;
	t_span	trim;
}	t_line;

static const char	COMMENT_LINE[] =
	"# colours by huewire (huewire uninstall removes these lines)";

static const t_rule	RULES[] = {
	{TARGET_TMUX, "source-file -q ", PLACE_END, SCOPE_ANY, false},
	{TARGET_GHOSTTY, "config-file = ?", PLACE_END, SCOPE_ANY, false},
	{TARGET_MAKO, "include=", PLACE_TOP, SCOPE_GLOBAL, true},
	{TARGET_FUZZEL, "include=", PLACE_MAIN, SCOPE_MAIN, false},
	{TARGET_SWAY, "include ", PLACE_END, SCOPE_ANY, false}
};

static const t_rule	*find_rule(t_target target);
static bool			valid_in(const t_include_in *in, const t_rule **rule);
static const char	*line_ending(const char *text, size_t len);
static t_span		trim_spaces(const char *s, size_t n);
static bool			next_line(const char *text, size_t len, size_t *pos,
						t_line *out);
static bool			span_eq(t_span a, const char *b);
static bool			is_include_line(t_span trim, const t_rule *r,
						const char *path);
static bool			update_scope(t_scope scope, t_span trim, bool in_scope);
static bool			has_line(const t_include_in *in, const t_rule *r);
static void			put_block(t_text *out, const t_rule *r, const char *path,
						const char *eol);
static void			add_end(const t_include_in *in, const t_rule *r,
						const char *eol, t_text *out);
static void			add_top(const t_include_in *in, const t_rule *r,
						const char *eol, t_text *out);
static void			add_main(const t_include_in *in, const t_rule *r,
						const char *eol, t_text *out);

bool	includes_has(const t_include_in *in)
{
	const t_rule	*r;

	if (!valid_in(in, &r))
		return (false);
	return (has_line(in, r));
}

t_err	includes_add(const t_include_in *in, t_text *out)
{
	const t_rule	*r;
	const char		*eol;

	/* 1. validate inputs before touching out */
	if (out == NULL || !valid_in(in, &r))
		return (ERR_BAD_INPUT);
	if (out->data == NULL || out->cap == 0)
		return (ERR_NO_SPACE);
	*out = text_init(out->data, out->cap);
	/* 2. already there: keep the input bytes unchanged */
	if (has_line(in, r))
	{
		text_putn(out, in->text, in->len);
		if (out->full)
			return (ERR_NO_SPACE);
		return (ERR_OK);
	}
	/* 3. insert the comment and include line where this app wants them */
	eol = line_ending(in->text, in->len);
	switch (r->place)
	{
		case PLACE_END:
			add_end(in, r, eol, out);
			break ;
		case PLACE_TOP:
			add_top(in, r, eol, out);
			break ;
		case PLACE_MAIN:
			add_main(in, r, eol, out);
			break ;
	}
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

t_err	includes_remove(const t_include_in *in, t_text *out)
{
	const t_rule	*r;
	bool			has_pending;
	t_line			pending;

	/* 1. validate inputs and reset out */
	if (out == NULL || !valid_in(in, &r))
		return (ERR_BAD_INPUT);
	if (out->data == NULL || out->cap == 0)
		return (ERR_NO_SPACE);
	*out = text_init(out->data, out->cap);
	if (in->text == NULL || in->len == 0)
		return (ERR_OK);
	/* 2. copy lines, cutting each active include and its comment/blank */
	size_t			pos;
	bool			in_scope;
	bool			skip_blank;
	t_line			ln;

	pos = 0;
	in_scope = true;
	has_pending = false;
	skip_blank = false;
	while (next_line(in->text, in->len, &pos, &ln))
	{
		in_scope = update_scope(r->scope, ln.trim, in_scope);
		if (skip_blank)
		{
			skip_blank = false;
			if (ln.content_len == 0)
				continue ;
		}
		if (in_scope && is_include_line(ln.trim, r, in->path))
		{
			has_pending = false;
			skip_blank = r->blank_after;
			continue ;
		}
		if (has_pending)
		{
			text_putn(out, in->text + pending.raw_start,
				pending.raw_end - pending.raw_start);
			has_pending = false;
		}
		if (span_eq(ln.trim, COMMENT_LINE))
		{
			pending = ln;
			has_pending = true;
			continue ;
		}
		text_putn(out, in->text + ln.raw_start, ln.raw_end - ln.raw_start);
	}
	/* 3. keep an unpaired huewire comment at end of file */
	if (has_pending)
		text_putn(out, in->text + pending.raw_start,
			pending.raw_end - pending.raw_start);
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

static const t_rule	*find_rule(t_target target)
{
	size_t	i;
	size_t	n;

	n = sizeof(RULES) / sizeof(RULES[0]);
	for (i = 0; i < n; i++)
	{
		if (RULES[i].target == target)
			return (&RULES[i]);
	}
	return (NULL);
}

static bool	valid_in(const t_include_in *in, const t_rule **rule)
{
	if (in == NULL || in->path == NULL || in->path[0] == '\0')
		return (false);
	if (in->text == NULL && in->len != 0)
		return (false);
	*rule = find_rule(in->target);
	return (*rule != NULL);
}

/* line ending of the file's first line: "\r\n" or "\n" */
static const char	*line_ending(const char *text, size_t len)
{
	const char	*nl;

	if (text == NULL || len == 0)
		return ("\n");
	nl = memchr(text, '\n', len);
	if (nl != NULL && nl > text && nl[-1] == '\r')
		return ("\r\n");
	return ("\n");
}

static t_span	trim_spaces(const char *s, size_t n)
{
	while (n > 0 && (s[0] == ' ' || s[0] == '\t'))
	{
		s++;
		n--;
	}
	while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t'))
		n--;
	return ((t_span){s, n});
}

static bool	next_line(const char *text, size_t len, size_t *pos, t_line *out)
{
	const char	*nl;
	size_t		end;

	if (*pos >= len)
		return (false);
	out->raw_start = *pos;
	nl = memchr(text + *pos, '\n', len - *pos);
	if (nl != NULL)
	{
		out->raw_end = (size_t)(nl - text) + 1;
		end = (size_t)(nl - text);
		if (end > *pos && text[end - 1] == '\r')
			end--;
	}
	else
	{
		out->raw_end = len;
		end = len;
	}
	out->content_len = end - *pos;
	out->trim = trim_spaces(text + *pos, out->content_len);
	*pos = out->raw_end;
	return (true);
}

static bool	span_eq(t_span a, const char *b)
{
	size_t	blen;

	blen = strlen(b);
	return (a.n == blen && memcmp(a.s, b, blen) == 0);
}

static bool	is_include_line(t_span trim, const t_rule *r, const char *path)
{
	size_t	plen;
	size_t	path_len;

	plen = strlen(r->prefix);
	path_len = strlen(path);
	if (trim.n != plen + path_len)
		return (false);
	if (memcmp(trim.s, r->prefix, plen) != 0)
		return (false);
	return (memcmp(trim.s + plen, path, path_len) == 0);
}

static bool	update_scope(t_scope scope, t_span trim, bool in_scope)
{
	if (trim.n == 0 || trim.s[0] != '[')
		return (in_scope);
	switch (scope)
	{
		case SCOPE_ANY:
			return (in_scope);
		case SCOPE_GLOBAL:
			return (false);
		case SCOPE_MAIN:
			return (span_eq(trim, "[main]"));
	}
	assert(0 && "unreachable t_scope");
	return (false);
}

static bool	has_line(const t_include_in *in, const t_rule *r)
{
	size_t	pos;
	bool	in_scope;
	t_line	ln;

	if (in->text == NULL || in->len == 0)
		return (false);
	pos = 0;
	in_scope = true;
	while (next_line(in->text, in->len, &pos, &ln))
	{
		in_scope = update_scope(r->scope, ln.trim, in_scope);
		if (in_scope && is_include_line(ln.trim, r, in->path))
			return (true);
	}
	return (false);
}

static void	put_block(t_text *out, const t_rule *r, const char *path,
				const char *eol)
{
	text_put(out, COMMENT_LINE);
	text_put(out, eol);
	text_put(out, r->prefix);
	text_put(out, path);
	text_put(out, eol);
	if (r->blank_after)
		text_put(out, eol);
}

static void	add_end(const t_include_in *in, const t_rule *r,
				const char *eol, t_text *out)
{
	/* 1. keep existing bytes; add a newline before our lines if missing */
	if (in->text != NULL && in->len > 0)
	{
		text_putn(out, in->text, in->len);
		if (in->text[in->len - 1] != '\n')
			text_put(out, eol);
	}
	/* 2. append our comment and include line */
	put_block(out, r, in->path, eol);
}

static void	add_top(const t_include_in *in, const t_rule *r,
				const char *eol, t_text *out)
{
	put_block(out, r, in->path, eol);
	if (in->text != NULL && in->len > 0)
		text_putn(out, in->text, in->len);
}

static void	add_main(const t_include_in *in, const t_rule *r,
				const char *eol, t_text *out)
{
	size_t	pos;
	t_line	ln;

	/* 1. insert right after the first [main] header line */
	pos = 0;
	while (in->text != NULL && next_line(in->text, in->len, &pos, &ln))
	{
		if (span_eq(ln.trim, "[main]"))
		{
			text_putn(out, in->text, ln.raw_end);
			if (ln.raw_end == ln.raw_start + ln.content_len)
				text_put(out, eol);
			put_block(out, r, in->path, eol);
			text_putn(out, in->text + ln.raw_end,
				in->len - ln.raw_end);
			return ;
		}
	}
	/* 2. no [main] header: fall back to the top */
	add_top(in, r, eol, out);
}
