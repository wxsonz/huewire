/* sys/state/state.c: the chosen theme or pair, in a text file under
** XDG_STATE_HOME. sys/state/CONTRACT.md */
#define _POSIX_C_SOURCE 200809L

#include "state.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../core/text/text.h"
#include "../files/files.h"
#include "../marks/marks.h"
#include "../paths/paths.h"

#define STATE_MAX_BYTES 65536
#define STATE_LINES_MAX 2

typedef enum e_kind
{
	KIND_THEME,
	KIND_LIGHT,
	KIND_DARK,
	KIND_COUNT
}	t_kind;

/* each line starts with its keyword and one space */
static const char *const	KEYWORD[KIND_COUNT] = {"theme ", "light ", "dark "};

/* path = <XDG_STATE_HOME>/huewire/state; ERR_NOT_FOUND without a home */
static t_err	state_path(t_text *path)
{
	t_err	err;

	err = paths_dir(XDG_STATE, path);
	if (err != ERR_OK)
		return (err);
	text_put(path, "/huewire/state");
	if (path->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* the file's bytes into buf (room for STATE_MAX_BYTES + 1) and their count
** into *len; a missing file is *len 0 and *found false. A file over the
** limit is ERR_BAD_INPUT. */
static t_err	file_read(const char *path, char *buf, size_t *len, bool *found)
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
	while (*len <= STATE_MAX_BYTES)
	{
		got = read(fd, buf + *len, STATE_MAX_BYTES + 1 - *len);
		if (got < 0 && errno == EINTR)
			continue;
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
	if (*len > STATE_MAX_BYTES)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* one line (without its '\n') as a keyword and a name: ERR_BAD_INPUT for
** an unknown word, a missing space, an empty name or a name too long */
static t_err	line_parse(const char *line, size_t n, t_kind *kind,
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
			*kind = (t_kind)k;
			text_putn(name, line + klen, n - klen);
			return (ERR_OK);
		}
	}
	return (ERR_BAD_INPUT);
}

/* the file's text into out: one "theme" line, or "light" then "dark" */
static t_err	text_parse(const char *buf, size_t len, t_choice *out)
{
	t_kind		kind[STATE_LINES_MAX];
	uint32_t	lines;
	size_t		pos;
	size_t		n;
	const char	*nl;
	t_text		name;

	/* 1. a NUL makes the file not text */
	if (len > 0 && memchr(buf, '\0', len) != NULL)
		return (ERR_BAD_INPUT);
	/* 2. each line, the last one with or without its '\n' */
	lines = 0;
	for (pos = 0; pos < len; pos += n + 1)
	{
		nl = memchr(buf + pos, '\n', len - pos);
		n = (size_t)(nl - (buf + pos));
		if (nl == NULL)
			n = len - pos;
		if (lines == STATE_LINES_MAX)
			return (ERR_BAD_INPUT);
		name = text_init(out->name[lines], NAME_MAX_LEN);
		if (line_parse(buf + pos, n, &kind[lines], &name) != ERR_OK)
			return (ERR_BAD_INPUT);
		lines++;
	}
	/* 3. no line: nothing chosen; else the lines must be a known shape */
	if (lines == 0)
		return (ERR_OK);
	if (lines == 1 && kind[0] == KIND_THEME)
		out->count = 1;
	else if (lines == 2 && kind[0] == KIND_LIGHT && kind[1] == KIND_DARK)
		out->count = 2;
	else
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

t_err	state_load(t_choice *out)
{
	char	pathbuf[PATH_MAX_LEN];
	char	buf[STATE_MAX_BYTES + 1];
	t_text	path;
	size_t	len;
	bool	found;
	t_err	err;

	memset(out, 0, sizeof(*out));
	/* 1. where the file is */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = state_path(&path);
	if (err == ERR_OK)
		err = file_read(path.data, buf, &len, &found);
	/* 2. no file: nothing chosen */
	if (err == ERR_OK && found)
		err = text_parse(buf, len, out);
	/* 3. a refused file leaves nothing behind */
	if (err != ERR_OK)
		memset(out, 0, sizeof(*out));
	return (err);
}

/* 1 when name is one non-empty line short enough to be read back */
static bool	name_ok(const char *name)
{
	size_t	n;

	n = strnlen(name, NAME_MAX_LEN);
	return (n > 0 && n < NAME_MAX_LEN && strchr(name, '\n') == NULL);
}

t_err	state_save(const t_choice *c)
{
	char	pathbuf[PATH_MAX_LEN];
	char	databuf[2 * (NAME_MAX_LEN + 8)];
	t_text	path;
	t_text	data;
	bool	changed;
	t_err	err;

	/* 1. one theme or a pair, with names that read back */
	if (c->count < 1 || c->count > 2 || !name_ok(c->name[0])
		|| (c->count == 2 && !name_ok(c->name[1])))
		return (ERR_BAD_INPUT);
	/* 2. the file's text */
	data = text_init(databuf, sizeof(databuf));
	if (c->count == 1)
		text_putf(&data, "theme %s\n", c->name[0]);
	else
		text_putf(&data, "light %s\ndark %s\n", c->name[0], c->name[1]);
	/* 3. where it goes, then written only if the bytes change */
	path = text_init(pathbuf, sizeof(pathbuf));
	err = state_path(&path);
	if (err != ERR_OK)
		return (err);
	err = files_write(path.data, data.data, data.len, &changed);
	if (err != ERR_OK)
		return (err);
	/* 4. record the saved theme(s) in marks' recent; ignore marks errors */
	t_marks	*marks;

	marks = malloc(sizeof(*marks));
	if (marks != NULL)
	{
		if (marks_load(marks) == ERR_OK
			&& marks_seen(marks, c->name[0]) == ERR_OK
			&& (c->count == 1 || marks_seen(marks, c->name[1]) == ERR_OK))
			(void)marks_save(marks);
		free(marks);
	}
	return (ERR_OK);
}
