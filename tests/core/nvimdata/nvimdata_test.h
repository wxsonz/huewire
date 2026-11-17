/* tests/core/nvimdata/nvimdata_test.h: helpers for core/nvimdata's tests:
** the repo's files, gcs as the reference (a Python script run with
** python3 -I in the session, importing $HW_GCS), and line-by-line compares.
** core/nvimdata/CONTRACT.md */
#ifndef NVIMDATA_TEST_H
# define NVIMDATA_TEST_H

# include "hwtest.h"
# include <stdint.h>
# include <sys/wait.h>
# include "../../../core/nvimdata/nvimdata.h"

# define NT_PATH (PATH_MAX_LEN + 256)
# define NT_LINE 4096
# define NT_MAX_FAILS 8

static const char	*g_nt_roles[ROLE_COUNT] = {
	"bg", "fg", "cursor", "cursor_text", "sel_bg", "sel_fg",
	"surface0", "surface1", "surface2", "overlay", "subtle", "muted",
	"red", "green", "yellow", "blue", "magenta", "cyan", "orange",
	"accent", "on_accent",
	"red_bg", "green_bg", "yellow_bg", "blue_bg", "cyan_bg"
};

static inline const char	*nt_env(const char *name, const char *dflt)
{
	const char	*v;

	v = getenv(name);
	if (v == NULL || v[0] == '\0')
		return (dflt);
	return (v);
}

/* the repo's root: $HW_TESTLIB/../.. */
static inline void	nt_root_path(char *out, size_t cap, const char *rel)
{
	const char	*lib;

	lib = getenv("HW_TESTLIB");
	if (lib == NULL || lib[0] == '\0')
	{
		fprintf(stderr, "nvimdata_test: HW_TESTLIB is not set\n");
		exit(2);
	}
	snprintf(out, cap, "%s/../../%s", lib, rel);
}

/* skips unless $HW_GCS/gcs/ is there (hw_need_gcs) */
static inline void	nt_need_gcs(void)
{
	char		path[NT_PATH];
	struct stat	st;

	snprintf(path, sizeof(path), "%s/gcs", nt_env("HW_GCS", ""));
	if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
		hw_skip("no gcs at $HW_GCS");
}

/* a whole file into malloc'd memory, NUL after it; NULL when unreadable */
static inline char	*nt_slurp(const char *path, size_t *len)
{
	FILE	*f;
	char	*s;
	long	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return (NULL);
	fseek(f, 0, SEEK_END);
	n = ftell(f);
	rewind(f);
	s = malloc((size_t)n + 1);
	if (s == NULL || fread(s, 1, (size_t)n, f) != (size_t)n)
	{
		fclose(f);
		free(s);
		return (NULL);
	}
	fclose(f);
	s[n] = '\0';
	*len = (size_t)n;
	return (s);
}

/* writes script into the session and runs it with python3 -I and args;
** returns its stdout (malloc'd, NUL-terminated); exits 2 when it fails */
static inline char	*nt_python(const char *script, const char *args)
{
	char	path[NT_PATH];
	char	cmd[3 * NT_PATH];
	char	*out;
	size_t	len;
	size_t	cap;
	size_t	n;
	FILE	*f;
	int		st;

	snprintf(path, sizeof(path), "%s/nt_ref.py", getenv("HOME"));
	f = fopen(path, "w");
	if (f == NULL || fputs(script, f) < 0 || fclose(f) != 0)
	{
		fprintf(stderr, "nvimdata_test: cannot write %s\n", path);
		exit(2);
	}
	snprintf(cmd, sizeof(cmd), "'%s' -I '%s' %s",
		nt_env("PYTHON3", "python3"), path, args);
	f = popen(cmd, "r");
	if (f == NULL)
	{
		perror("nvimdata_test: popen");
		exit(2);
	}
	cap = 1 << 16;
	len = 0;
	out = malloc(cap);
	while (out != NULL && (n = fread(out + len, 1, cap - len - 1, f)) > 0)
	{
		len += n;
		if (cap - len < 2)
			out = realloc(out, cap *= 2);
	}
	st = pclose(f);
	if (out == NULL || !WIFEXITED(st) || WEXITSTATUS(st) != 0)
	{
		fprintf(stderr, "nvimdata_test: the reference script failed (%d)\n",
			WIFEXITED(st) ? WEXITSTATUS(st) : -1);
		exit(2);
	}
	out[len] = '\0';
	return (out);
}

/* a double as Python's struct.pack(">d", x).hex() */
static inline void	nt_hex(char *out, double d)
{
	uint64_t	bits;

	memcpy(&bits, &d, sizeof(bits));
	snprintf(out, 17, "%016llx", (unsigned long long)bits);
}

static inline const char	*nt_role(t_role r, char *tmp)
{
	if ((unsigned)r < ROLE_COUNT)
		return (g_nt_roles[r]);
	snprintf(tmp, 32, "?role%u", (unsigned)r);
	return (tmp);
}

/* "none", "role:<name>", "mix:<hex>", "tint:<name>:<hex>" */
static inline void	nt_colour(char *out, size_t cap, t_nv_colour c)
{
	char	hex[17];
	char	tmp[32];

	nt_hex(hex, c.t);
	if (c.kind == NV_NONE)
		snprintf(out, cap, "none");
	else if (c.kind == NV_ROLE)
		snprintf(out, cap, "role:%s", nt_role(c.role, tmp));
	else if (c.kind == NV_MIX)
		snprintf(out, cap, "mix:%s", hex);
	else if (c.kind == NV_TINT)
		snprintf(out, cap, "tint:%s:%s", nt_role(c.role, tmp), hex);
	else
		snprintf(out, cap, "?kind%u", (unsigned)c.kind);
}

static inline void	nt_rgb(char *out, t_rgb c)
{
	snprintf(out, 8, "#%02x%02x%02x", c.r, c.g, c.b);
}

/* compares want and got, both lines ending in '\n', in order; prints the
** first NT_MAX_FAILS differences; returns the number of differing lines */
static inline int	nt_compare_lines(const char *what, const char *want,
	const char *got)
{
	int			bad;
	int			line;
	const char	*we;
	const char	*ge;

	bad = 0;
	line = 1;
	while (*want != '\0' || *got != '\0')
	{
		we = strchr(want, '\n');
		ge = strchr(got, '\n');
		we = we ? we : want + strlen(want);
		ge = ge ? ge : got + strlen(got);
		if (we - want != ge - got || memcmp(want, got, we - want) != 0)
		{
			if (bad < NT_MAX_FAILS)
				fprintf(stderr, "%s %d:\n  want %.*s\n  got  %.*s\n", what,
					line, (int)(we - want), want, (int)(ge - got), got);
			bad++;
		}
		want = *we ? we + 1 : we;
		got = *ge ? ge + 1 : ge;
		line++;
	}
	return (bad);
}

/* appends a formatted line to a malloc'd buffer */
static inline void	nt_append(char **buf, size_t *len, size_t *cap,
	const char *line)
{
	size_t	n;

	n = strlen(line);
	while (*len + n + 1 > *cap)
	{
		*cap = *cap ? *cap * 2 : 1 << 16;
		*buf = realloc(*buf, *cap);
		if (*buf == NULL)
			exit(2);
	}
	memcpy(*buf + *len, line, n + 1);
	*len += n;
}

#endif
