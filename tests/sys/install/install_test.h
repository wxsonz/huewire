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

/* sets a key in the fake spicetify's stored config (<session>/spice/<key>) */
static inline void	it_spice_set(const char *key, const char *val)
{
	char	path[PATH_MAX_LEN];
	char	line[1024];

	snprintf(path, sizeof(path), "%s/spice/%s", g_hw_session, key);
	snprintf(line, sizeof(line), "%s\n", val);
	it_write(path, line, strlen(line));
}

/* 1 when the fake spicetify's stored key holds want ("" also matches unset) */
static inline int	it_spice_is(const char *key, const char *want)
{
	char	path[PATH_MAX_LEN];
	char	*got;
	size_t	len;
	int		ok;

	snprintf(path, sizeof(path), "%s/spice/%s", g_hw_session, key);
	got = at_read(path, &len);
	if (got == NULL)
		return (want[0] == '\0');
	got[strcspn(got, "\r\n")] = '\0';
	ok = strcmp(got, want) == 0;
	if (!ok)
		fprintf(stderr, "spice %s: got '%s', want '%s'\n", key, got, want);
	free(got);
	return (ok);
}

/* writes a fake spicetify in <session>/bin behaving as real spicetify:
** drops a --value before `--`, prints nothing with `-q`, stores keys in
** <session>/spice/<key>; logs "<prefix>$*" to ran; sets PATH, unsets record */
static inline void	it_fake_spicetify(const char *prefix, const char *ran)
{
	char	bin[PATH_MAX_LEN];
	char	state[PATH_MAX_LEN];
	char	script[PATH_MAX_LEN + 16];
	FILE	*f;

	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(state, sizeof(state), "%s/spice", g_hw_session);
	mkdir(bin, 0755);
	mkdir(state, 0755);
	snprintf(script, sizeof(script), "%s/spicetify", bin);
	f = fopen(script, "w");
	if (f == NULL)
		hw_skip("test setup: could not write fake spicetify");
	fprintf(f, "#!/bin/sh\n"
		"printf '%%s%%s\\n' '%s' \"$*\" >> '%s'\n"
		"if [ -s '%s/.first_run' ]; then\n"
		"  : > '%s/.first_run'\n"
		"  printf '\\033[0;31merror\\033[0m Could not detect \"prefs\"\\n'\n"
		"  printf '\\033[0;32msuccess\\033[0m Default config-xpui.ini\\n'\n"
		"  exit 0\n"
		"fi\n"
		"quiet=0\n"
		"while [ $# -gt 0 ]; do\n"
		"  case \"$1\" in\n"
		"    -q) quiet=1; shift ;;\n"
		"    -n) shift ;;\n"
		"    config) shift; break ;;\n"
		"    *) shift ;;\n"
		"  esac\n"
		"done\n"
		"after=0; key=''; saw_pair=0; dropped=0\n"
		"while [ $# -gt 0 ]; do\n"
		"  w=$1; shift\n"
		"  if [ \"$after\" -eq 0 ] && [ \"$w\" = '--' ]; then\n"
		"    after=1; continue\n"
		"  fi\n"
		"  if [ \"$after\" -eq 0 ]; then\n"
		"    case \"$w\" in\n"
		"      -q) quiet=1; continue ;;\n"
		"      -n) continue ;;\n"
		"      --*) dropped=1; continue ;;\n"
		"    esac\n"
		"  fi\n"
		"  if [ -z \"$key\" ]; then key=$w\n"
		"  else printf '%%s\\n' \"$w\" > '%s'\"/$key\"; key=''; saw_pair=1\n"
		"  fi\n"
		"done\n"
		"if [ -n \"$key\" ] && [ \"$saw_pair\" -eq 0 ] && [ \"$dropped\" -eq 0 ]; then\n"
		"  if [ \"$quiet\" -eq 0 ]; then\n"
		"    val=''\n"
		"    if [ -f '%s'\"/$key\" ]; then\n"
		"      IFS= read -r val < '%s'\"/$key\" || true\n"
		"    fi\n"
		"    printf '%%s\\n' \"$val\"\n"
		"  fi\n"
		"fi\n"
		"exit 0\n",
		prefix, ran, state, state, state, state, state);
	fclose(f);
	chmod(script, 0755);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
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
