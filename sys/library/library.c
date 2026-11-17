/* sys/library/library.c: finds a theme by name in the theme folders and
** loads it. sys/library/CONTRACT.md */
#include "library.h"
#include "../../core/text/text.h"
#include "../../core/theme/theme.h"
#include "../paths/paths.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* 1 MiB: a bigger theme file is refused (B4) */
# define THEME_FILE_MAX 1048576u

/* B3: an empty name, "." or "..", or a relative name with a "/" in it */
static bool	name_is_bad(const char *name)
{
	if (name[0] == '\0')
		return (true);
	if (name[0] == '/')
		return (false);
	if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
		return (true);
	return (strchr(name, '/') != NULL);
}

/* a regular file, or a link to one: stat follows links (B1) */
static bool	is_regular(const char *file)
{
	struct stat	st;

	if (stat(file, &st) != 0)
		return (false);
	return (S_ISREG(st.st_mode));
}

/* appends base, sub, "/", name to path if that is a regular file (B1).
** ERR_OK if it was appended, ERR_NOT_FOUND if not, ERR_NO_SPACE if the
** file's path does not fit */
static t_err	match_at(const char *base, const char *sub, const char *name,
	t_text *path)
{
	char	file[PATH_MAX_LEN];
	t_text	t;

	t = text_init(file, sizeof(file));
	text_put(&t, base);
	text_put(&t, sub);
	text_put(&t, "/");
	text_put(&t, name);
	if (t.full)
		return (ERR_NO_SPACE);
	if (!is_regular(file))
		return (ERR_NOT_FOUND);
	text_put(path, file);
	if (path->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

/* match_at under the XDG dir of kind (paths_dir gives the dir) */
static t_err	match_xdg(t_xdg kind, const char *sub, const char *name,
	t_text *path)
{
	char	base[PATH_MAX_LEN];
	t_text	dir;
	t_err	err;

	dir = text_init(base, sizeof(base));
	err = paths_dir(kind, &dir);
	if (err != ERR_OK)
		return (err);
	if (dir.full)
		return (ERR_NO_SPACE);
	return (match_at(dir.data, sub, name, path));
}

/* each dir of XDG_DATA_DIRS, in the order given, as dir/ghostty/themes */
static t_err	match_data_dirs(const char *name, t_text *path)
{
	char	list[PATH_MAX_LEN];
	t_text	dirs;

	/* 1. the dirs as one colon-separated list */
	t_err	err;

	dirs = text_init(list, sizeof(list));
	err = paths_data_dirs(&dirs);
	if (err != ERR_OK)
		return (err);
	if (dirs.full)
		return (ERR_NO_SPACE);
	/* 2. try each dir in turn; an empty one is skipped */
	char	*seg;

	seg = dirs.data;
	while (seg != NULL)
	{
		t_err	found;
		char	*colon;
		char	*next;

		colon = strchr(seg, ':');
		next = NULL;
		if (colon != NULL)
		{
			*colon = '\0';
			next = colon + 1;
		}
		if (seg[0] != '\0')
		{
			found = match_at(seg, "/ghostty/themes", name, path);
			if (found != ERR_NOT_FOUND)
				return (found);
		}
		seg = next;
	}
	return (ERR_NOT_FOUND);
}

t_err	library_find(const char *name, t_text *path)
{
	/* 1. a name that can't name a theme file */
	if (name_is_bad(name))
		return (ERR_BAD_INPUT);
	/* 2. an absolute name is the path itself, if it is a regular file */
	if (name[0] == '/')
	{
		if (!is_regular(name))
			return (ERR_NOT_FOUND);
		text_put(path, name);
		if (path->full)
			return (ERR_NO_SPACE);
		return (ERR_OK);
	}
	/* 3. the search order (B1): config, then data, then XDG_DATA_DIRS */
	t_err	err;

	err = match_xdg(XDG_CONFIG, "/ghostty/themes", name, path);
	if (err != ERR_NOT_FOUND)
		return (err);
	err = match_xdg(XDG_DATA, "/huewire/themes", name, path);
	if (err != ERR_NOT_FOUND)
		return (err);
	return (match_data_dirs(name, path));
}

/* reads file into buf (THEME_FILE_MAX + 1 bytes); len is its size. ERR_IO
** if it can't be opened or read, ERR_BAD_INPUT if it is over the limit */
static t_err	read_file(const char *file, char *buf, size_t *len)
{
	FILE	*f;

	/* 1. open it */
	f = fopen(file, "rb");
	if (f == NULL)
		return (ERR_IO);
	/* 2. read one byte past the limit, so an over-long file shows */
	*len = fread(buf, 1, THEME_FILE_MAX + 1, f);
	if (ferror(f) != 0)
	{
		fclose(f);
		return (ERR_IO);
	}
	fclose(f);
	/* 3. too big */
	if (*len > THEME_FILE_MAX)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* reads the theme file and parses it into raw (theme_parse) */
static t_err	read_theme(const char *file, t_raw *raw)
{
	char	*text;
	size_t	len;
	t_err	err;

	/* 1. a buffer for the whole file */
	text = malloc(THEME_FILE_MAX + 1);
	if (text == NULL)
		return (ERR_NO_SPACE);
	/* 2. read it */
	err = read_file(file, text, &len);
	if (err != ERR_OK)
	{
		free(text);
		return (err);
	}
	/* 3. parse it; a file theme_parse refuses is ERR_BAD_INPUT */
	err = theme_parse(text, len, raw);
	free(text);
	if (err != ERR_OK)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

t_err	library_load(const char *name, t_raw *out)
{
	char	file[PATH_MAX_LEN];
	t_text	found;
	t_raw	raw;
	t_err	err;

	/* 1. the name must fit in raw.name with its NUL */
	if (strlen(name) >= NAME_MAX_LEN)
		return (ERR_BAD_INPUT);
	/* 2. find the file */
	found = text_init(file, sizeof(file));
	err = library_find(name, &found);
	if (err != ERR_OK)
		return (err);
	/* 3. read and parse it */
	memset(&raw, 0, sizeof(raw));
	err = read_theme(found.data, &raw);
	if (err != ERR_OK)
		return (err);
	/* 4. name and source go in only now, so an error leaves out alone */
	snprintf(raw.name, sizeof(raw.name), "%s", name);
	snprintf(raw.source, sizeof(raw.source), "%s", found.data);
	*out = raw;
	return (ERR_OK);
}

/* not built yet: the task that adds B6 replaces this */
t_err	library_list(t_text *names, uint32_t *count)
{
	(void)names;
	*count = 0;
	return (ERR_NOT_BUILT);
}
