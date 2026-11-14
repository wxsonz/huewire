/* sys/config/sysconfig.c: the user's config file, folders resolved.
** sys/config/CONTRACT.md; the XDG folders come from sys/paths. */
#include "sysconfig.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../../core/config/config.h"
#include "../../core/text/text.h"
#include "../../sys/paths/paths.h"

/* a config file bigger than this is refused, not read */
# define CONFIG_MAX_BYTES 1048576

/* "$XDG_CONFIG_HOME/huewire/config.toml" into path (cap bytes) */
static t_err	config_file_path(char *path, size_t cap)
{
	t_text	t;
	t_err	r;

	t = text_init(path, cap);
	r = paths_dir(XDG_CONFIG, &t);
	if (r != ERR_OK)
		return (r);
	text_put(&t, "/huewire/config.toml");
	if (t.full)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* the whole file at path, into *data (malloc'd: the caller frees it) and
** its size into *len. ERR_NOT_FOUND when there is no file; ERR_IO when it
** can't be read; ERR_BAD_INPUT when it is over CONFIG_MAX_BYTES. err names
** the path for the last two. */
static t_err	read_file(const char *path, char **data, size_t *len,
			t_text *err)
{
	FILE	*f;
	char	*buf;
	size_t	n;

	/* 1. open it: a file that isn't there means the defaults */
	f = fopen(path, "rb");
	if (f == NULL && errno == ENOENT)
		return (ERR_NOT_FOUND);
	if (f == NULL)
	{
		text_putf(err, "%s: %s\n", path, strerror(errno));
		return (ERR_IO);
	}
	/* 2. read one byte past the limit: that is how "too big" shows */
	buf = malloc(CONFIG_MAX_BYTES + 1);
	if (buf == NULL)
	{
		fclose(f);
		text_putf(err, "%s: out of memory\n", path);
		return (ERR_NO_SPACE);
	}
	n = fread(buf, 1, CONFIG_MAX_BYTES + 1, f);
	if (ferror(f))
	{
		/* a folder reads as EISDIR */
		text_putf(err, "%s: %s\n", path, strerror(errno));
		fclose(f);
		free(buf);
		return (ERR_IO);
	}
	fclose(f);
	/* 3. too big is refused whole, not read in part */
	if (n > CONFIG_MAX_BYTES)
	{
		free(buf);
		text_putf(err, "%s: bigger than 1 MiB\n", path);
		return (ERR_BAD_INPUT);
	}
	*data = buf;
	*len = n;
	return (ERR_OK);
}

/* a leading ~/ or a lone ~ in the account's dir becomes $HOME; any other
** dir is kept as written */
static t_err	expand_home(t_account *a, t_text *err)
{
	char	dir[PATH_MAX_LEN];
	t_text	t;

	/* 1. only ~ and ~/... are expanded */
	if (a->dir[0] != '~')
		return (ERR_OK);
	if (a->dir[1] != '/' && a->dir[1] != '\0')
		return (ERR_OK);
	/* 2. $HOME, then the rest of the dir after the ~ */
	const char	*home;

	home = getenv("HOME");
	if (home == NULL || home[0] == '\0')
	{
		text_putf(err, "%s: HOME is not set\n", a->dir);
		return (ERR_BAD_INPUT);
	}
	t = text_init(dir, sizeof(dir));
	text_put(&t, home);
	text_put(&t, a->dir + 1);
	/* 3. a dir too long for PATH_MAX_LEN is refused, never cut */
	if (t.full)
	{
		text_putf(err, "%s: the folder is too long\n", a->dir);
		return (ERR_BAD_INPUT);
	}
	/* 4. the resolved dir replaces the one written */
	strcpy(a->dir, dir);
	return (ERR_OK);
}

/* whether dir is a folder; a link to one counts, a dangling link does not */
static bool	is_folder(const char *dir)
{
	struct stat	st;

	if (stat(dir, &st) != 0)
		return (false);
	return (S_ISDIR(st.st_mode));
}

/* every account: its dir with $HOME in place of ~, and whether it exists */
static t_err	resolve_all(t_config *c, t_text *err)
{
	uint32_t	i;
	t_err		r;

	for (i = 0; i < c->naccounts; i++)
	{
		r = expand_home(&c->account[i], err);
		if (r != ERR_OK)
			return (r);
		c->account[i].exists = is_folder(c->account[i].dir);
	}
	return (ERR_OK);
}

t_err	config_load(t_config *out, t_text *err)
{
	char	path[PATH_MAX_LEN];
	char	*data;
	size_t	len;
	t_err	r;

	/* 1. the defaults: a missing file keeps them, a refused one too */
	config_defaults(out);
	/* 2. where the file is */
	r = config_file_path(path, sizeof(path));
	if (r != ERR_OK)
		return (r);
	/* 3. read it: no file means the defaults, resolved */
	r = read_file(path, &data, &len, err);
	if (r == ERR_NOT_FOUND)
		return (resolve_all(out, err));
	if (r != ERR_OK)
		return (r);
	/* 4. parse it; a refused file leaves its err line and the defaults */
	r = config_parse(data, len, out, err);
	free(data);
	if (r != ERR_OK)
		return (r);
	/* 5. then the folders */
	return (resolve_all(out, err));
}
