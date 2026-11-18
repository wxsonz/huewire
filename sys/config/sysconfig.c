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

/* $HOME, or NULL when it is unset, empty or relative (as sys/paths) */
static const char	*home_dir(void)
{
	const char	*home;

	home = getenv("HOME");
	if (home == NULL || home[0] != '/')
		return (NULL);
	return (home);
}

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

/* a leading ~/ or a lone ~ in path (cap bytes) becomes $HOME; any other
** path is kept as written */
static t_err	expand_home(char *path, size_t cap, t_text *err)
{
	char		dir[PATH_MAX_LEN];
	t_text		t;
	const char	*home;

	/* 1. only ~ and ~/... are expanded */
	if (path[0] != '~')
		return (ERR_OK);
	if (path[1] != '/' && path[1] != '\0')
		return (ERR_OK);
	/* 2. $HOME, then the rest of the path after the ~ */
	home = home_dir();
	if (home == NULL)
	{
		text_putf(err, "%s: HOME is not set\n", path);
		return (ERR_BAD_INPUT);
	}
	t = text_init(dir, cap);
	text_put(&t, home);
	text_put(&t, path + 1);
	/* 3. a path too long for cap is refused, never cut */
	if (t.full)
	{
		text_putf(err, "%s: the folder is too long\n", path);
		return (ERR_BAD_INPUT);
	}
	/* 4. the resolved path replaces the one written */
	strcpy(path, dir);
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

static bool	is_yaml_ws(char c)
{
	return (c == ' ' || c == '\t' || c == '\n'
		|| c == '\r' || c == '\f' || c == '\v');
}

static bool	is_skin_char(char c)
{
	if (c >= 'A' && c <= 'Z')
		return (true);
	if (c >= 'a' && c <= 'z')
		return (true);
	if (c >= '0' && c <= '9')
		return (true);
	return (c == '_' || c == '-');
}

/* first match of gcs's multi-line ^\s*skin:\s*([A-Za-z0-9_-]+) in data;
** writes it into out (cap bytes) when it fits, returns whether found */
static bool	yaml_skin_match(const char *data, size_t len, char *out,
			size_t cap)
{
	size_t	i;
	size_t	j;
	size_t	k;
	size_t	start;

	i = 0;
	while (i < len)
	{
		/* 1. ^\s*skin: at the start of a line */
		j = i;
		while (j < len && is_yaml_ws(data[j]))
			j++;
		if (j + 5 <= len && memcmp(data + j, "skin:", 5) == 0)
		{
			/* 2. \s*([A-Za-z0-9_-]+) after the colon */
			k = j + 5;
			while (k < len && is_yaml_ws(data[k]))
				k++;
			start = k;
			while (k < len && is_skin_char(data[k]))
				k++;
			if (k > start)
			{
				if (k - start >= cap)
					return (false);
				memcpy(out, data + start, k - start);
				out[k - start] = '\0';
				return (true);
			}
		}
		/* 3. advance to the next line start */
		i = j;
		while (i < len && data[i] != '\n')
			i++;
		if (i < len)
			i++;
	}
	return (false);
}

/* reads skin[0]'s name from <home>/config.yaml (a file or a link to one,
** up to CONFIG_MAX_BYTES) when present and matching; leaves skin empty
** when none */
static t_err	read_yaml_skin(const char *home, char *skin, size_t cap,
			t_text *err)
{
	char		path[PATH_MAX_LEN];
	t_text		t;
	struct stat	st;
	FILE		*f;
	char		*buf;
	size_t		n;

	/* 1. build <home>/config.yaml and check it is a regular file */
	t = text_init(path, sizeof(path));
	text_put(&t, home);
	text_put(&t, "/config.yaml");
	if (t.full)
		return (ERR_OK);
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode))
		return (ERR_OK);
	/* 2. read up to CONFIG_MAX_BYTES */
	f = fopen(path, "rb");
	if (f == NULL)
		return (ERR_OK);
	buf = malloc(CONFIG_MAX_BYTES);
	if (buf == NULL)
	{
		fclose(f);
		text_putf(err, "%s: out of memory\n", path);
		return (ERR_NO_SPACE);
	}
	n = fread(buf, 1, CONFIG_MAX_BYTES, f);
	if (!ferror(f))
		yaml_skin_match(buf, n, skin, cap);
	fclose(f);
	free(buf);
	return (ERR_OK);
}

/* drop skin[0] and move the remaining skins down in order */
static void	drop_skin0(t_config *c)
{
	uint32_t	i;

	for (i = 1; i < c->nskins; i++)
		c->skin[i - 1] = c->skin[i];
	c->nskins--;
}

/* skin[0]'s empty home: non-empty $HERMES_HOME, else ~/.hermes;
** sets *dropped = true when default ~/.hermes needs an unset HOME */
static t_err	set_skin0_home(t_config *c, bool *dropped, t_text *err)
{
	const char	*env;
	t_text		t;

	*dropped = false;
	if (c->skin[0].home[0] != '\0')
		return (ERR_OK);
	/* 1. non-empty $HERMES_HOME wins over ~/.hermes */
	env = getenv("HERMES_HOME");
	if (env != NULL && env[0] != '\0')
	{
		t = text_init(c->skin[0].home, sizeof(c->skin[0].home));
		text_put(&t, env);
		if (t.full)
		{
			text_putf(err, "%s: the folder is too long\n", env);
			return (ERR_BAD_INPUT);
		}
		return (ERR_OK);
	}
	/* 2. default ~/.hermes is dropped when HOME is unset */
	if (home_dir() == NULL)
	{
		drop_skin0(c);
		*dropped = true;
		return (ERR_OK);
	}
	strcpy(c->skin[0].home, "~/.hermes");
	return (ERR_OK);
}

/* skin[0]'s home and ~ rule for every skin; config.yaml for skin[0]'s
** empty skin, dropping skin[0] when no name is found (or its default
** ~/.hermes needs an unset HOME) */
static t_err	resolve_skins(t_config *c, t_text *err)
{
	uint32_t	i;
	t_err		r;
	bool		dropped;

	if (c->nskins == 0)
		return (ERR_OK);
	/* 1. skin[0]'s empty home: $HERMES_HOME, else ~/.hermes (or drop) */
	r = set_skin0_home(c, &dropped, err);
	if (r != ERR_OK)
		return (r);
	/* 2. the ~ rule on every skin's home */
	for (i = 0; i < c->nskins; i++)
	{
		r = expand_home(c->skin[i].home, sizeof(c->skin[i].home), err);
		if (r != ERR_OK)
			return (r);
	}
	if (dropped)
		return (ERR_OK);
	/* 3. skin[0]'s empty skin: config.yaml, or drop skin[0] */
	if (c->skin[0].skin[0] == '\0')
	{
		r = read_yaml_skin(c->skin[0].home, c->skin[0].skin,
				sizeof(c->skin[0].skin), err);
		if (r != ERR_OK)
			return (r);
	}
	if (c->skin[0].skin[0] == '\0')
		drop_skin0(c);
	return (ERR_OK);
}

/* every account and hermes skin: folders and skin[0] resolved */
static t_err	resolve_all(t_config *c, t_text *err)
{
	uint32_t	i;
	t_err		r;

	for (i = 0; i < c->naccounts; i++)
	{
		r = expand_home(c->account[i].dir, sizeof(c->account[i].dir),
				err);
		if (r != ERR_OK)
			return (r);
		c->account[i].exists = is_folder(c->account[i].dir);
	}
	return (resolve_skins(c, err));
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
	if (r == ERR_NOT_FOUND)
		text_put(err, "config folder: neither XDG_CONFIG_HOME nor HOME "
			"is an absolute path\n");
	else if (r != ERR_OK)
		text_put(err, "config folder: the config file path is too "
			"long\n");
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
