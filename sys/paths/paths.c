/* sys/paths/paths.c: the XDG base directories, with the spec's defaults.
** sys/paths/CONTRACT.md */
#include "paths.h"

#include <stdlib.h>
#include <string.h>

#include "../../core/text/text.h"

/* the variable each kind reads, and its default under $HOME */
static const char	*const VAR_NAME[XDG_COUNT] = {"XDG_CONFIG_HOME",
	"XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME",
	"XDG_RUNTIME_DIR"};
static const char	*const DEFAULT_SUFFIX[XDG_COUNT] = {"/.config",
	"/.local/share", "/.local/state", "/.cache", NULL};
static const char	DATA_DIRS_DEFAULT[] = "/usr/local/share:/usr/share";

/* the value of an absolute variable, or NULL if unset, empty or relative */
static const char	*env_absolute(const char *name)
{
	const char	*value;

	value = getenv(name);
	if (value == NULL || value[0] != '/')
		return (NULL);
	return (value);
}

/* the first len bytes of path, minus trailing '/', but never fewer than keep */
static size_t	span_trim(const char *path, size_t len, size_t keep)
{
	while (len > keep && path[len - 1] == '/')
		len--;
	return (len);
}

/* ERR_OK while out holds everything put in it, else ERR_NO_SPACE */
static t_err	fit_result(const t_text *out)
{
	if (out->full)
		return (ERR_NO_SPACE);
	return (ERR_OK);
}

t_err	paths_dir(t_xdg kind, t_text *out)
{
	/* 1. a set, absolute variable gives the directory */
	const char	*value;

	value = env_absolute(VAR_NAME[kind]);
	if (value != NULL)
	{
		text_putn(out, value, span_trim(value, strlen(value), 1));
		return (fit_result(out));
	}
	/* 2. the runtime directory has no default */
	if (kind == XDG_RUNTIME)
		return (ERR_NOT_FOUND);
	/* 3. the default lies under HOME, which must be absolute too */
	const char	*home;

	home = env_absolute("HOME");
	if (home == NULL)
		return (ERR_NOT_FOUND);
	text_putn(out, home, span_trim(home, strlen(home), 0));
	text_put(out, DEFAULT_SUFFIX[kind]);
	return (fit_result(out));
}

t_err	paths_data_dirs(t_text *out)
{
	const char	*list;
	bool		kept;

	/* 1. XDG_DATA_DIRS; unset counts as empty */
	list = getenv("XDG_DATA_DIRS");
	if (list == NULL)
		list = "";
	kept = false;
	/* 2. keep each absolute entry, in order, joined by ':' */
	const char	*entry;
	size_t		len;

	entry = list;
	while (true)
	{
		len = strcspn(entry, ":");
		if (entry[0] == '/')
		{
			if (kept)
				text_put(out, ":");
			text_putn(out, entry, span_trim(entry, len, 1));
			kept = true;
		}
		if (entry[len] == '\0')
			break;
		entry = entry + len + 1;
	}
	/* 3. no absolute entry is left: the default list */
	if (!kept)
		text_put(out, DATA_DIRS_DEFAULT);
	return (fit_result(out));
}
