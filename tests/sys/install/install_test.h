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

#endif
