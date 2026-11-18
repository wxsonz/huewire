/* sys/marks/marks.c: favourites, recent and hidden themes, kept between
** runs and seeded from Ghostty. sys/marks/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L

#include "marks.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../core/text/text.h"
#include "../files/files.h"
#include "../paths/paths.h"

#define MARKS_MAX_BYTES 1048576

typedef enum e_mark_kind
{
	KIND_FAV,
	KIND_RECENT,
	KIND_HIDDEN,
	KIND_COUNT
}	t_mark_kind;

/* each line in the marks file starts with its keyword and one space */
static const char *const	KEYWORD[KIND_COUNT] = {
	"fav ",
	"recent ",
	"hidden "
};

/* path = <XDG_STATE_HOME>/huewire/marks; ERR_NOT_FOUND without a home */
static t_err	marks_path(t_text *path)
{
	t_err	err;

	err = paths_dir(XDG_STATE, path);
	if (err != ERR_OK)
		return (err);
	text_put(path, "/huewire/marks");
	if (path->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* the file's bytes into buf (room for MARKS_MAX_BYTES + 1) and their
** count into *len; a missing file is *len 0 and *found false. A file
** over the limit is ERR_BAD_INPUT. */
static t_err	file_read(const char *path, char *buf, size_t *len,
			bool *found)
{
	ssize_t	got;
	int		fd;

	*len = 0;
	*found = false;
	/* 1. open it; O_NONBLOCK so a pipe in the way can't hang us */
	fd = open(path, O_RDONLY | O_NONBLOCK);
	if (fd < 0 && (errno == ENOENT || errno == ENOTDIR))
		return (ERR_OK);
	if (fd < 0)
		return (ERR_IO);
	*found = true;
	/* 2. read until the end, or one byte past the limit */
	while (*len <= MARKS_MAX_BYTES)
	{
		got = read(fd, buf + *len, MARKS_MAX_BYTES + 1 - *len);
		if (got < 0 && errno == EINTR)
			continue ;
		if (got < 0)
		{
			close(fd);
			return (ERR_IO);
		}
		if (got == 0)
			break ;
		*len += (size_t)got;
	}
	close(fd);
	if (*len > MARKS_MAX_BYTES)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* 1 when name is one non-empty line short enough to be read back */
static bool	name_ok(const char *name)
{
	size_t	n;

	if (name == NULL)
		return (false);
	n = strnlen(name, NAME_MAX_LEN);
	return (n > 0 && n < NAME_MAX_LEN && strchr(name, '\n') == NULL);
}

/* index of name in the n-item array items[n][NAME_MAX_LEN], or n */
static uint32_t	list_find(const char *items, uint32_t n, const char *name)
{
	uint32_t	i;

	for (i = 0; i < n; i++)
	{
		if (strcmp(items + (size_t)i * NAME_MAX_LEN, name) == 0)
			return (i);
	}
	return (n);
}

/* append name to items[*n]; caller checked *n < cap and name length */
static void	list_add(char *items, uint32_t *n, const char *name)
{
	char	*dst;

	dst = items + (size_t)(*n) * NAME_MAX_LEN;
	snprintf(dst, NAME_MAX_LEN, "%s", name);
	(*n)++;
}

/* remove name from items[*n] preserving order; returns whether removed */
static bool	list_remove(char *items, uint32_t *n, const char *name)
{
	uint32_t	i;
	size_t		tail;

	i = list_find(items, *n, name);
	if (i == *n)
		return (false);
	tail = (size_t)(*n - 1 - i) * NAME_MAX_LEN;
	if (tail > 0)
		memmove(items + (size_t)i * NAME_MAX_LEN,
			items + (size_t)(i + 1) * NAME_MAX_LEN, tail);
	(*n)--;
	memset(items + (size_t)(*n) * NAME_MAX_LEN, 0, NAME_MAX_LEN);
	return (true);
}

/* one line (without its '\n') as a keyword and a name */
static t_err	line_parse(const char *line, size_t n, t_mark_kind *kind,
			t_text *name)
{
	size_t	klen;
	int		k;

	for (k = 0; k < KIND_COUNT; k++)
	{
		klen = strlen(KEYWORD[k]);
		if (n > klen && memcmp(line, KEYWORD[k], klen) == 0)
		{
			if (n - klen >= NAME_MAX_LEN)
				return (ERR_BAD_INPUT);
			*kind = (t_mark_kind)k;
			text_putn(name, line + klen, n - klen);
			return (ERR_OK);
		}
	}
	return (ERR_BAD_INPUT);
}

/* append one parsed line to the matching list in out */
static t_err	text_add_line(t_marks *out, t_mark_kind kind, const char *name)
{
	switch (kind)
	{
	case KIND_FAV:
		if (out->nfav >= MARKS_MAX)
			return (ERR_BAD_INPUT);
		list_add((char *)out->fav, &out->nfav, name);
		return (ERR_OK);
	case KIND_RECENT:
		if (out->nrecent >= MARKS_RECENT)
			return (ERR_BAD_INPUT);
		list_add((char *)out->recent, &out->nrecent, name);
		return (ERR_OK);
	case KIND_HIDDEN:
		if (out->nhidden >= MARKS_MAX)
			return (ERR_BAD_INPUT);
		list_add((char *)out->hidden, &out->nhidden, name);
		return (ERR_OK);
	case KIND_COUNT:
		break ;
	}
	assert(0 && "marks: invalid kind");
	return (ERR_BAD_INPUT);
}

/* the file's text into out */
static t_err	text_parse(const char *buf, size_t len, t_marks *out)
{
	size_t		pos;
	size_t		n;
	const char	*nl;
	t_mark_kind	kind;
	char		tmp[NAME_MAX_LEN];
	t_text		name;

	/* 1. a NUL makes the file not text */
	if (len > 0 && memchr(buf, '\0', len) != NULL)
		return (ERR_BAD_INPUT);
	/* 2. each line, the last one with or without its '\n' */
	for (pos = 0; pos < len; pos += n + 1)
	{
		nl = memchr(buf + pos, '\n', len - pos);
		n = (size_t)(nl - (buf + pos));
		if (nl == NULL)
			n = len - pos;
		name = text_init(tmp, sizeof(tmp));
		if (line_parse(buf + pos, n, &kind, &name) != ERR_OK)
			return (ERR_BAD_INPUT);
		if (text_add_line(out, kind, tmp) != ERR_OK)
			return (ERR_BAD_INPUT);
	}
	return (ERR_OK);
}

static bool	is_space(char c)
{
	return (c == ' ' || c == '\t');
}

/* trim spaces, tabs and '\r' from [*s, *s + *len) */
static void	trim_span(const char **s, size_t *len)
{
	while (*len > 0 && is_space(**s))
	{
		(*s)++;
		(*len)--;
	}
	while (*len > 0 && (is_space((*s)[*len - 1])
		|| (*s)[*len - 1] == '\r'))
		(*len)--;
}

/* add one theme name from Ghostty's config to fav, once, if it fits */
static void	ghostty_add_fav(t_marks *out, const char *s, size_t len)
{
	char	name[NAME_MAX_LEN];

	trim_span(&s, &len);
	if (len == 0 || len >= NAME_MAX_LEN)
		return ;
	if (memchr(s, '\0', len) != NULL)
		return ;
	if (out->nfav >= MARKS_MAX)
		return ;
	memcpy(name, s, len);
	name[len] = '\0';
	if (list_find((const char *)out->fav, out->nfav, name) == out->nfav)
		list_add((char *)out->fav, &out->nfav, name);
}

/* parse the value after `theme =`: single name, or `light:A,dark:B` */
static void	ghostty_parse_value(t_marks *out, const char *val, size_t len)
{
	const char	*comma;
	size_t		tlen;
	const char	*tok;

	trim_span(&val, &len);
	if ((len >= 6 && memcmp(val, "light:", 6) == 0)
		|| (len >= 5 && memcmp(val, "dark:", 5) == 0))
	{
		while (len > 0)
		{
			comma = memchr(val, ',', len);
			tlen = (size_t)(comma - val);
			if (comma == NULL)
				tlen = len;
			tok = val;
			trim_span(&tok, &tlen);
			if (tlen >= 6 && memcmp(tok, "light:", 6) == 0)
			{
				tok += 6;
				tlen -= 6;
			}
			else if (tlen >= 5 && memcmp(tok, "dark:", 5) == 0)
			{
				tok += 5;
				tlen -= 5;
			}
			ghostty_add_fav(out, tok, tlen);
			if (comma == NULL)
				break ;
			len -= (size_t)(comma - val) + 1;
			val = comma + 1;
		}
		return ;
	}
	ghostty_add_fav(out, val, len);
}

/* one Ghostty config line: `theme = X` or `# theme = X` */
static void	ghostty_parse_line(t_marks *out, const char *line, size_t len)
{
	/* 1. leading spaces and optional `#` */
	while (len > 0 && is_space(line[0]))
	{
		line++;
		len--;
	}
	if (len > 0 && line[0] == '#')
	{
		line++;
		len--;
		while (len > 0 && is_space(line[0]))
		{
			line++;
			len--;
		}
	}
	/* 2. `theme`, spaces, `=` */
	if (len < 5 || memcmp(line, "theme", 5) != 0)
		return ;
	line += 5;
	len -= 5;
	while (len > 0 && is_space(line[0]))
	{
		line++;
		len--;
	}
	if (len == 0 || line[0] != '=')
		return ;
	ghostty_parse_value(out, line + 1, len - 1);
}

/* read <config>/ghostty/config, else config.ghostty, into buf */
static t_err	ghostty_read(char *buf, size_t *len, bool *found)
{
	char		pathbuf[PATH_MAX_LEN];
	t_text		cfg;
	t_err		err;
	const char	*rel;
	int			i;

	*len = 0;
	*found = false;
	for (i = 0; i < 2; i++)
	{
		rel = "/ghostty/config";
		if (i == 1)
			rel = "/ghostty/config.ghostty";
		cfg = text_init(pathbuf, sizeof(pathbuf));
		err = paths_dir(XDG_CONFIG, &cfg);
		if (err == ERR_NOT_FOUND)
			return (ERR_OK);
		if (err != ERR_OK)
			return (err);
		text_put(&cfg, rel);
		if (cfg.full)
			return (ERR_NO_SPACE);
		err = file_read(cfg.data, buf, len, found);
		if (err != ERR_OK || *found)
			return (err);
	}
	return (ERR_OK);
}

/* seed fav from Ghostty's config when no marks file exists */
static t_err	ghostty_seed(t_marks *out, char *buf)
{
	size_t		len;
	bool		found;
	t_err		err;
	size_t		pos;
	size_t		n;
	const char	*nl;

	/* 1. read Ghostty's config if present */
	err = ghostty_read(buf, &len, &found);
	if (err != ERR_OK || !found)
		return (err);
	/* 2. scan each line for theme = X */
	for (pos = 0; pos < len; pos += n + 1)
	{
		nl = memchr(buf + pos, '\n', len - pos);
		n = (size_t)(nl - (buf + pos));
		if (nl == NULL)
			n = len - pos;
		ghostty_parse_line(out, buf + pos, n);
	}
	return (ERR_OK);
}

t_err	marks_load(t_marks *out)
{
	char	pathbuf[PATH_MAX_LEN];
	t_text	path;
	char	*buf;
	size_t	len;
	bool	found;
	t_err	err;

	memset(out, 0, sizeof(*out));
	/* 1. where the file is */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = marks_path(&path);
	if (err != ERR_OK)
		return (err);
	/* 2. read the marks file, or seed from Ghostty when missing */
	buf = malloc(MARKS_MAX_BYTES + 1);
	if (buf == NULL)
		return (ERR_NO_SPACE);
	err = file_read(path.data, buf, &len, &found);
	if (err == ERR_OK && found)
		err = text_parse(buf, len, out);
	else if (err == ERR_OK)
		err = ghostty_seed(out, buf);
	free(buf);
	/* 3. a refused file leaves nothing behind */
	if (err != ERR_OK)
		memset(out, 0, sizeof(*out));
	return (err);
}

/* 1 when all counts and names in m are valid to save */
static bool	marks_valid(const t_marks *m)
{
	uint32_t	i;

	if (m->nfav > MARKS_MAX || m->nrecent > MARKS_RECENT
		|| m->nhidden > MARKS_MAX)
		return (false);
	for (i = 0; i < m->nfav; i++)
	{
		if (!name_ok(m->fav[i]))
			return (false);
	}
	for (i = 0; i < m->nrecent; i++)
	{
		if (!name_ok(m->recent[i]))
			return (false);
	}
	for (i = 0; i < m->nhidden; i++)
	{
		if (!name_ok(m->hidden[i]))
			return (false);
	}
	return (true);
}

t_err	marks_save(const t_marks *m)
{
	char		pathbuf[PATH_MAX_LEN];
	t_text		path;
	char		*buf;
	size_t		cap;
	t_text		data;
	bool		changed;
	t_err		err;
	uint32_t	i;

	/* 1. validate counts and every name */
	if (!marks_valid(m))
		return (ERR_BAD_INPUT);
	/* 2. where it goes */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = marks_path(&path);
	if (err != ERR_OK)
		return (err);
	/* 3. format each group in order */
	cap = (size_t)(m->nfav + m->nrecent + m->nhidden)
		* (NAME_MAX_LEN + 8) + 1;
	buf = malloc(cap);
	if (buf == NULL)
		return (ERR_NO_SPACE);
	data = text_init(buf, cap);
	for (i = 0; i < m->nfav; i++)
		text_putf(&data, "fav %s\n", m->fav[i]);
	for (i = 0; i < m->nrecent; i++)
		text_putf(&data, "recent %s\n", m->recent[i]);
	for (i = 0; i < m->nhidden; i++)
		text_putf(&data, "hidden %s\n", m->hidden[i]);
	assert(!data.full && "marks_save: buffer overflow");
	/* 4. write only when bytes change */
	err = files_write(path.data, data.data, data.len, &changed);
	free(buf);
	return (err);
}

t_err	marks_apply(t_marks *m, t_mark_op op, const char *name)
{
	if (!name_ok(name))
		return (ERR_BAD_INPUT);
	switch (op)
	{
	case MARK_OP_FAV:
		if (list_find((const char *)m->fav, m->nfav, name) < m->nfav)
		{
			list_remove((char *)m->hidden, &m->nhidden, name);
			return (ERR_OK);
		}
		if (m->nfav >= MARKS_MAX)
			return (ERR_NO_SPACE);
		list_remove((char *)m->hidden, &m->nhidden, name);
		list_add((char *)m->fav, &m->nfav, name);
		return (ERR_OK);
	case MARK_OP_UNFAV:
		list_remove((char *)m->fav, &m->nfav, name);
		return (ERR_OK);
	case MARK_OP_HIDE:
		if (list_find((const char *)m->hidden, m->nhidden, name) < m->nhidden)
		{
			list_remove((char *)m->fav, &m->nfav, name);
			list_remove((char *)m->recent, &m->nrecent, name);
			return (ERR_OK);
		}
		if (m->nhidden >= MARKS_MAX)
			return (ERR_NO_SPACE);
		list_remove((char *)m->fav, &m->nfav, name);
		list_remove((char *)m->recent, &m->nrecent, name);
		list_add((char *)m->hidden, &m->nhidden, name);
		return (ERR_OK);
	case MARK_OP_UNHIDE:
		list_remove((char *)m->hidden, &m->nhidden, name);
		return (ERR_OK);
	}
	assert(0 && "marks_apply: invalid op");
	return (ERR_BAD_INPUT);
}

t_err	marks_seen(t_marks *m, const char *name)
{
	uint32_t	pos;
	uint32_t	keep;

	if (!name_ok(name))
		return (ERR_BAD_INPUT);
	/* 1. unhiding a hidden theme when set */
	list_remove((char *)m->hidden, &m->nhidden, name);
	/* 2. move to front of recent, or push onto front */
	pos = list_find((const char *)m->recent, m->nrecent, name);
	if (pos == 0 && m->nrecent > 0)
		return (ERR_OK);
	if (pos < m->nrecent)
	{
		memmove(m->recent[1], m->recent[0], (size_t)pos * NAME_MAX_LEN);
	}
	else
	{
		keep = m->nrecent;
		if (keep >= MARKS_RECENT)
			keep = MARKS_RECENT - 1;
		else
			m->nrecent++;
		if (keep > 0)
			memmove(m->recent[1], m->recent[0],
				(size_t)keep * NAME_MAX_LEN);
	}
	snprintf(m->recent[0], NAME_MAX_LEN, "%s", name);
	return (ERR_OK);
}

t_mark	marks_of(const t_marks *m, const char *name)
{
	if (name == NULL)
		return (MARK_NONE);
	if (list_find((const char *)m->fav, m->nfav, name) < m->nfav)
		return (MARK_FAV);
	if (list_find((const char *)m->hidden, m->nhidden, name) < m->nhidden)
		return (MARK_HIDDEN);
	if (list_find((const char *)m->recent, m->nrecent, name) < m->nrecent)
		return (MARK_RECENT);
	return (MARK_NONE);
}
