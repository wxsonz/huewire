/* sys/library/library.c: finds a theme by name in the theme folders and
** loads it. sys/library/CONTRACT.md */
#include "library.h"
#include "../../core/text/text.h"
#include "../../core/theme/theme.h"
#include "../paths/paths.h"
#include <dirent.h>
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

/* a theme folder's check: ERR_NOT_FOUND means "nothing here, go on to the
** next folder", anything else ends the walk (each_folder) */
typedef t_err	(*t_folder_fn)(const char *folder, void *ctx);

/* calls fn on base + sub, if that fits; ERR_NO_SPACE if it does not */
static t_err	folder_call(const char *base, const char *sub, t_folder_fn fn,
	void *ctx)
{
	char	folder[PATH_MAX_LEN];
	t_text	t;

	t = text_init(folder, sizeof(folder));
	text_put(&t, base);
	text_put(&t, sub);
	if (t.full)
		return (ERR_NO_SPACE);
	return (fn(folder, ctx));
}

/* folder_call under the XDG dir of kind (paths_dir gives the dir) */
static t_err	folder_xdg(t_xdg kind, const char *sub, t_folder_fn fn,
	void *ctx)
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
	return (folder_call(dir.data, sub, fn, ctx));
}

/* each dir of XDG_DATA_DIRS, in the order given, as dir/ghostty/themes */
static t_err	folder_data_dirs(t_folder_fn fn, void *ctx)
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
			found = folder_call(seg, "/ghostty/themes", fn, ctx);
			if (found != ERR_NOT_FOUND)
				return (found);
		}
		seg = next;
	}
	return (ERR_NOT_FOUND);
}

/* fn on each theme folder in the B1 order, until one gives something other
** than ERR_NOT_FOUND; that is the result. ERR_NOT_FOUND if none did. The
** one folder list that library_find and library_list share */
static t_err	each_folder(t_folder_fn fn, void *ctx)
{
	t_err	err;

	err = folder_xdg(XDG_CONFIG, "/ghostty/themes", fn, ctx);
	if (err != ERR_NOT_FOUND)
		return (err);
	err = folder_xdg(XDG_DATA, "/huewire/themes", fn, ctx);
	if (err != ERR_NOT_FOUND)
		return (err);
	return (folder_data_dirs(fn, ctx));
}

/* what library_find asks of each folder */
typedef struct s_find
{
	const char	*name;
	t_text		*path;
}	t_find;

/* appends folder, "/", name to the path if that is a regular file (B1).
** ERR_OK if it was appended, ERR_NOT_FOUND if not, ERR_NO_SPACE if the
** file's path does not fit */
static t_err	find_in(const char *folder, void *ctx)
{
	const t_find	*find;
	char			file[PATH_MAX_LEN];
	t_text			t;

	find = ctx;
	t = text_init(file, sizeof(file));
	text_put(&t, folder);
	text_put(&t, "/");
	text_put(&t, find->name);
	if (t.full)
		return (ERR_NO_SPACE);
	if (!is_regular(file))
		return (ERR_NOT_FOUND);
	text_put(find->path, file);
	if (find->path->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

t_err	library_find(const char *name, t_text *path)
{
	t_find	find;

	/* 1. a name that can't name a theme file; a relative name of
	** NAME_MAX_LEN bytes or more is one too (B3) */
	if (name_is_bad(name))
		return (ERR_BAD_INPUT);
	if (name[0] != '/' && strlen(name) >= NAME_MAX_LEN)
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
	find.name = name;
	find.path = path;
	return (each_folder(find_in, &find));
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

/* the names library_list has found so far, one NAME_MAX_LEN record each */
typedef struct s_names
{
	char	(*rec)[NAME_MAX_LEN];
	size_t	count;
	size_t	cap;
}	t_names;

/* B6: a name B3 accepts that does not start with a dot */
static bool	name_is_listed(const char *name)
{
	if (name[0] == '.' || strlen(name) >= NAME_MAX_LEN)
		return (false);
	return (!name_is_bad(name));
}

/* keeps name in names, growing the records; ERR_NO_SPACE if malloc fails */
static t_err	names_add(t_names *names, const char *name)
{
	char	(*grown)[NAME_MAX_LEN];
	size_t	cap;

	if (names->count == names->cap)
	{
		cap = names->cap * 2;
		if (cap == 0)
			cap = 64;
		grown = realloc(names->rec, cap * NAME_MAX_LEN);
		if (grown == NULL)
			return (ERR_NO_SPACE);
		names->rec = grown;
		names->cap = cap;
	}
	snprintf(names->rec[names->count], NAME_MAX_LEN, "%s", name);
	names->count++;
	return (ERR_OK);
}

/* what library_list asks of each folder: keeps every listed theme in it.
** ERR_NOT_FOUND (go on) if the folder was read or is missing */
static t_err	list_in(const char *folder, void *ctx)
{
	DIR				*dir;
	struct dirent	*e;
	char			file[PATH_MAX_LEN];
	t_text			t;
	t_err			err;

	dir = opendir(folder);
	if (dir == NULL)
		return (ERR_NOT_FOUND);
	err = ERR_NOT_FOUND;
	e = readdir(dir);
	while (e != NULL && err == ERR_NOT_FOUND)
	{
		t = text_init(file, sizeof(file));
		text_put(&t, folder);
		text_put(&t, "/");
		text_put(&t, e->d_name);
		if (name_is_listed(e->d_name) && !t.full && is_regular(file))
		{
			err = names_add(ctx, e->d_name);
			if (err == ERR_OK)
				err = ERR_NOT_FOUND;
		}
		e = readdir(dir);
	}
	closedir(dir);
	return (err);
}

/* qsort order of two records: strcmp */
static int	rec_cmp(const void *a, const void *b)
{
	return (strcmp(a, b));
}

t_err	library_list(t_text *names, uint32_t *count)
{
	t_names	found;
	t_err	err;
	size_t	i;

	/* 1. every listed name of every folder */
	*count = 0;
	found.rec = NULL;
	found.count = 0;
	found.cap = 0;
	err = each_folder(list_in, &found);
	if (err != ERR_NOT_FOUND)
	{
		free(found.rec);
		return (err);
	}
	/* 2. sorted by strcmp, so a name found in two folders sits twice in a
	** row (qsort is not called on NULL: no names, no records) */
	if (found.count > 0)
		qsort(found.rec, found.count, NAME_MAX_LEN, rec_cmp);
	/* 3. each name once, with its NUL */
	for (i = 0; i < found.count; i++)
	{
		if (i > 0 && strcmp(found.rec[i], found.rec[i - 1]) == 0)
			continue ;
		text_putn(names, found.rec[i], strlen(found.rec[i]) + 1);
		if (!names->full)
			(*count)++;
	}
	free(found.rec);
	if (names->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}
