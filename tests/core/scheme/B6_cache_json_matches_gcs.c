/* B6: for every theme in $HW_THEMES (blue) and a pair, scheme_cache_json
** equals gcs_ref.py cache byte for byte (less its last newline); out too
** small sets out->full. core/scheme/CONTRACT.md */
#include "scheme_test.h"
#include <dirent.h>
#include <sys/wait.h>

#define MAX_SHOWN 20
#define MAX_FILE (1 << 20)
#define CANARY 'Z'

static char			g_python[PATH_MAX_LEN];
static char			g_ref[PATH_MAX_LEN];
static char			g_text[MAX_FILE + 1];
static char			g_json[ST_JSON_CAP];
static char			g_want[ST_JSON_CAP];
static char			g_buf[ST_JSON_CAP + 1];
static t_schemes	g_s;
static int			g_shown;

static int	b6_fail(const char *spec, const char *what)
{
	g_hw_failed++;
	if (g_shown++ < MAX_SHOWN)
		fprintf(stderr, "FAIL: B6 '%s': %s\n", spec, what);
	return (1);
}

/* HW_GCS's default lives under the real HOME: expand before the session */
static void	b6_setup_env(void)
{
	const char	*v;
	const char	*home;
	char		gcs[PATH_MAX_LEN];

	v = getenv("PYTHON3");
	snprintf(g_python, sizeof(g_python), "%s", v && *v ? v : "python3");
	v = getenv("HW_TESTLIB");
	if (v == NULL || *v == '\0')
		hw_skip("HW_TESTLIB not set");
	snprintf(g_ref, sizeof(g_ref), "%s/gcs_ref.py", v);
	home = getenv("HOME");
	v = getenv("HW_GCS");
	if (v == NULL || *v == '\0')
		v = "~/_dot/ghostty_colour_sync";
	if (v[0] == '~' && v[1] == '/' && home)
		snprintf(gcs, sizeof(gcs), "%s/%s", home, v + 2);
	else
		snprintf(gcs, sizeof(gcs), "%s", v);
	setenv("HW_GCS", gcs, 1);
}

/* the whole file into buf; its length, or -1 */
static long	b6_read(const char *path, char *buf, size_t cap)
{
	FILE	*f;
	size_t	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return (-1);
	n = fread(buf, 1, cap, f);
	fclose(f);
	return ((long)n);
}

/* runs python3 -I gcs_ref.py cache <spec> blue; strips its final '\n' */
static int	b6_gcs_cache(const char *spec, char *buf, size_t cap,
	size_t *out_len)
{
	int		fd[2];
	pid_t	pid;
	size_t	len;
	ssize_t	n;
	int		status;

	*out_len = 0;
	if (pipe(fd) != 0)
		return (-1);
	pid = fork();
	if (pid < 0)
		return (-1);
	if (pid == 0)
	{
		dup2(fd[1], STDOUT_FILENO);
		close(fd[0]);
		close(fd[1]);
		execlp(g_python, g_python, "-I", g_ref, "cache", spec, "blue",
			(char *)NULL);
		_exit(127);
	}
	close(fd[1]);
	len = 0;
	while (len + 1 < cap && (n = read(fd[0], buf + len, cap - 1 - len)) > 0)
		len += (size_t)n;
	close(fd[0]);
	if (len > 0 && buf[len - 1] == '\n')
		len--;
	buf[len] = '\0';
	*out_len = len;
	if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
		return (-1);
	if (WEXITSTATUS(status) == 77)
		hw_skip("gcs_ref.py: no gcs");
	return (WEXITSTATUS(status));
}

/* loads and builds one theme from themes/name with ACCENT_BLUE */
static int	b6_build(const char *themes, const char *name, t_scheme *out)
{
	char	path[PATH_MAX_LEN + NAME_MAX_LEN + 16];
	long	n;
	t_raw	*raw;
	t_err	err;

	snprintf(path, sizeof(path), "%s/%s", themes, name);
	n = b6_read(path, g_text, MAX_FILE);
	if (n < 0)
		return (b6_fail(name, "can't read the theme"));
	if (strlen(name) >= NAME_MAX_LEN || strlen(path) >= PATH_MAX_LEN)
		return (b6_fail(name, "name or path too long"));
	raw = calloc(1, sizeof(*raw));
	if (raw == NULL)
		return (b6_fail(name, "out of memory"));
	err = theme_parse(g_text, (size_t)n, raw);
	if (err != ERR_OK)
	{
		free(raw);
		return (b6_fail(name, "theme_parse failed"));
	}
	memcpy(raw->name, name, strlen(name) + 1);
	memcpy(raw->source, path, strlen(path) + 1);
	err = scheme_build(raw, ACCENT_BLUE, out);
	free(raw);
	if (err != ERR_OK)
		return (b6_fail(name, "scheme_build failed"));
	return (0);
}

/* compares scheme_cache_json(&g_s, digest) against gcs_ref.py cache spec */
static int	b6_compare(const char *spec, size_t *out_len)
{
	size_t	wlen;
	int		st;
	char	digest[17];
	t_text	t;

	st = b6_gcs_cache(spec, g_want, sizeof(g_want), &wlen);
	if (st != 0 || wlen < 32
		|| strncmp(g_want, "{\n \"digest\": \"", 14) != 0
		|| g_want[30] != '"')
		return (b6_fail(spec, "gcs_ref.py cache failed"));
	memcpy(digest, g_want + 14, 16);
	digest[16] = '\0';
	t = text_init(g_json, sizeof(g_json));
	scheme_cache_json(&g_s, digest, &t);
	if (t.full)
		return (b6_fail(spec, "scheme_cache_json set full"));
	if (t.len != wlen || memcmp(g_json, g_want, wlen) != 0)
	{
		b6_fail(spec, "cache JSON differs from gcs's");
		if (g_shown <= MAX_SHOWN)
			fprintf(stderr, "  got:\n%.*s\n  want:\n%.*s\n",
				(int)t.len, g_json, (int)wlen, g_want);
		return (1);
	}
	if (out_len != NULL)
		*out_len = wlen;
	return (0);
}

static void	b6_cap(const char *digest, size_t cap, size_t len, bool want_full)
{
	t_text	t;
	size_t	keep;
	char	msg[128];

	memset(g_buf, 'X', sizeof(g_buf));
	g_buf[cap] = CANARY;
	t = text_init(g_buf, cap);
	scheme_cache_json(&g_s, digest, &t);
	keep = want_full ? cap - 1 : len;
	snprintf(msg, sizeof(msg), "B6 cap %zu: full is %s", cap,
		want_full ? "set" : "not set");
	HW_CHECK(t.full == want_full, msg);
	snprintf(msg, sizeof(msg), "B6 cap %zu: keeps the first %zu bytes", cap,
		keep);
	HW_CHECK(t.len == keep && memcmp(g_buf, g_want, keep) == 0
		&& g_buf[keep] == '\0', msg);
	snprintf(msg, sizeof(msg), "B6 cap %zu: nothing written past cap", cap);
	HW_CHECK(g_buf[cap] == CANARY, msg);
}

int	main(void)
{
	const char		*themes;
	char			path[PATH_MAX_LEN + NAME_MAX_LEN + 2];
	char			pair_a[NAME_MAX_LEN];
	char			pair_b[NAME_MAX_LEN];
	char			spec[2 * NAME_MAX_LEN + 32];
	char			digest[17];
	DIR				*d;
	struct dirent	*e;
	struct stat		sb;
	int				count;
	size_t			len;

	b6_setup_env();
	hw_session_begin();
	st_need_built();
	themes = getenv("HW_THEMES");
	if (themes == NULL || *themes == '\0')
		hw_skip("HW_THEMES not set");
	d = opendir(themes);
	if (d == NULL)
		hw_skip("no HW_THEMES folder");
	count = 0;
	pair_a[0] = '\0';
	pair_b[0] = '\0';
	while ((e = readdir(d)) != NULL)
	{
		snprintf(path, sizeof(path), "%s/%s", themes, e->d_name);
		if (e->d_name[0] == '.' || stat(path, &sb) != 0
			|| !S_ISREG(sb.st_mode))
			continue ;
		memset(&g_s, 0, sizeof(g_s));
		g_s.count = 1;
		g_s.side[0] = SIDE_SINGLE;
		len = 0;
		if (b6_build(themes, e->d_name, &g_s.scheme[0]) == 0
			&& b6_compare(e->d_name, &len) == 0 && count == 0)
		{
			memcpy(digest, g_want + 14, 16);
			digest[16] = '\0';
			b6_cap(digest, 1, len, true);
			b6_cap(digest, len / 2, len, true);
			b6_cap(digest, len, len, true);
			b6_cap(digest, len + 1, len, false);
		}
		if (strpbrk(e->d_name, ",:") == NULL)
		{
			if (pair_a[0] == '\0')
				snprintf(pair_a, sizeof(pair_a), "%s", e->d_name);
			else if (pair_b[0] == '\0')
				snprintf(pair_b, sizeof(pair_b), "%s", e->d_name);
		}
		count++;
	}
	closedir(d);
	HW_CHECK(count > 0, "B6 found no themes in HW_THEMES");
	HW_CHECK(pair_a[0] != '\0' && pair_b[0] != '\0',
		"B6 found two themes for a pair");
	if (pair_a[0] != '\0' && pair_b[0] != '\0')
	{
		memset(&g_s, 0, sizeof(g_s));
		g_s.count = 2;
		g_s.side[0] = SIDE_LIGHT;
		g_s.side[1] = SIDE_DARK;
		snprintf(spec, sizeof(spec), "light:%s,dark:%s", pair_a, pair_b);
		len = 0;
		if (b6_build(themes, pair_a, &g_s.scheme[0]) == 0
			&& b6_build(themes, pair_b, &g_s.scheme[1]) == 0
			&& b6_compare(spec, &len) == 0)
		{
			memcpy(digest, g_want + 14, 16);
			digest[16] = '\0';
			b6_cap(digest, 1, len, true);
			b6_cap(digest, 2, len, true);
			b6_cap(digest, len / 2, len, true);
			b6_cap(digest, len, len, true);
			b6_cap(digest, len + 1, len, false);
			b6_cap(digest, len + 64, len, false);
		}
	}
	printf("B6: %d themes + 1 pair, %d failed\n", count, g_hw_failed);
	return (hw_done());
}
