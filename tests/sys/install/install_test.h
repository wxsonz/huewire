/* tests/sys/install/install_test.h: shared helpers for sys/install tests
** (sys/install/CONTRACT.md). Runs inside hw_session_begin() with
** HUEWIRE_RECORD. */
#ifndef INSTALL_TEST_H
# define INSTALL_TEST_H

# include "tests/sys/apply/apply_test.h"
# include "core/text/text.h"
# include "sys/install/install.h"
# include "sys/record/record.h"

/* $XDG_CONFIG_HOME/<rel> */
static inline void	it_cpath(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("XDG_CONFIG_HOME"), rel);
}

/* $XDG_CACHE_HOME/<rel> */
static inline void	it_cache_path(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("XDG_CACHE_HOME"), rel);
}

/* creates parent folders for path and writes len bytes (handles NULs, CRLF) */
static inline void	it_write(const char *path, const char *data, size_t len)
{
	char	dir[PATH_MAX_LEN];
	size_t	i;
	FILE	*f;

	snprintf(dir, sizeof(dir), "%s", path);
	for (i = 1; dir[i] != '\0'; i++)
	{
		if (dir[i] == '/')
		{
			dir[i] = '\0';
			mkdir(dir, 0755);
			dir[i] = '/';
		}
	}
	f = fopen(path, "wb");
	if (f == NULL)
		hw_skip("test setup: could not write file");
	if (len > 0 && fwrite(data, 1, len, f) != len)
		hw_skip("test setup: short write");
	fclose(f);
}

/* 1 when path exists and holds exactly the wlen bytes of want */
static inline int	it_same_bytes(const char *path, const char *want,
	size_t wlen)
{
	char	*got;
	size_t	len;
	int		ok;

	got = at_read(path, &len);
	ok = got != NULL && len == wlen && memcmp(got, want, wlen) == 0;
	if (!ok)
		fprintf(stderr, "bytes differ at %s (got %zu bytes, want %zu)\n",
			path, len, wlen);
	free(got);
	return (ok);
}

/* number of lines in s starting with prefix */
static inline int	it_lines(const char *s, const char *prefix)
{
	const char	*p;
	const char	*nl;
	size_t		plen;
	int			n;

	n = 0;
	plen = strlen(prefix);
	for (p = s; *p != '\0'; p = nl != NULL ? nl + 1 : p + strlen(p))
	{
		if (strncmp(p, prefix, plen) == 0)
			n++;
		nl = strchr(p, '\n');
	}
	return (n);
}

/* the lines sys/exec recorded so far (NULL: none yet); the caller frees */
static inline char	*it_recorded(void)
{
	size_t	len;

	return (at_read(getenv("HUEWIRE_RECORD"), &len));
}

/* 1 when haystack (may be NULL) holds needle */
static inline int	it_has(const char *haystack, const char *needle)
{
	return (haystack != NULL && strstr(haystack, needle) != NULL);
}

/* an XDG_DATA_DIRS folder of the test's own with a spotify.desktop of text,
** so no real /usr/share one is found */
static inline void	it_system_desktop(const char *text)
{
	char	dir[PATH_MAX_LEN];
	char	path[PATH_MAX_LEN + 64];

	snprintf(dir, sizeof(dir), "%s/sysdata", g_hw_session);
	snprintf(path, sizeof(path), "%s/applications/spotify.desktop", dir);
	it_write(path, text, strlen(text));
	setenv("XDG_DATA_DIRS", dir, 1);
}

/* $XDG_DATA_HOME/applications/spotify.desktop */
static inline void	it_desktop_path(char *buf, size_t cap)
{
	snprintf(buf, cap, "%s/applications/spotify.desktop",
		getenv("XDG_DATA_HOME"));
}

/* config.toml for the five apps of task 029 with hermes home $HOME/hh */
static inline void	it_write_config5(void)
{
	char	text[PATH_MAX_LEN + 256];

	snprintf(text, sizeof(text), "targets = [\"yazi\", \"claude\", "
		"\"hermes\", \"spicetify\", \"kde\"]\nhermes_home = \"%s/hh\"\n"
		"hermes_skin = \"mine\"\n", getenv("HOME"));
	at_write_config(text);
}

#endif
