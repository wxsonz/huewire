/* B1: for every theme in $HW_THEMES and each of the six accents,
** scheme_json of the built scheme (count 1, SIDE_SINGLE) equals gcs's
** json.dumps({"single": build(raw, accent)}, sort_keys=True), byte for
** byte (gcs_ref.py schemes). core/scheme/CONTRACT.md */
#include "scheme_test.h"
#include <dirent.h>
#include <sys/wait.h>

#define MAX_SHOWN 20
#define MAX_FILE (1 << 20)

static char		g_json[ST_JSON_CAP];
static char		g_text[MAX_FILE + 1];
static char		g_want[ST_JSON_CAP];
static t_schemes	g_s;
static int		g_shown;

static int	b1_fail(const char *theme, const char *accent, const char *what)
{
	g_hw_failed++;
	if (g_shown++ < MAX_SHOWN)
		fprintf(stderr, "FAIL: B1 '%s' %s: %s\n", theme, accent, what);
	return (1);
}

/* the whole file into buf; its length, or -1 */
static long	b1_read(const char *path, char *buf, size_t cap)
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

/* gcs_ref.py schemes <accent>: the folder it wrote; skips when gcs is absent */
static void	b1_ref(const char *accent, char *dir, size_t cap)
{
	char	cmd[8192];
	FILE	*p;
	int		st;
	size_t	n;

	snprintf(cmd, sizeof(cmd), "'%s' -I '%s/gcs_ref.py' schemes %s",
		getenv("PYTHON3"), getenv("HW_TESTLIB"), accent);
	p = popen(cmd, "r");
	if (p == NULL || fgets(dir, (int)cap, p) == NULL)
		dir[0] = '\0';
	st = p ? pclose(p) : -1;
	if (WIFEXITED(st) && WEXITSTATUS(st) == 77)
		hw_skip("gcs_ref.py: no gcs");
	n = strlen(dir);
	if (n && dir[n - 1] == '\n')
		dir[--n] = '\0';
	if (st != 0 || n == 0)
	{
		fprintf(stderr, "FAIL: B1 gcs_ref.py schemes %s failed (%d)\n",
			accent, st);
		exit(1);
	}
}

static int	b1_theme(const char *themes, const char *name, t_accent a,
	const char *refdir)
{
	char		path[PATH_MAX_LEN + NAME_MAX_LEN + 16];
	long		n;
	size_t		len;
	t_raw		*raw;
	t_err		err;

	snprintf(path, sizeof(path), "%s/%s", themes, name);
	n = b1_read(path, g_text, MAX_FILE);
	if (n < 0)
		return (b1_fail(name, g_st_accent[a], "can't read the theme"));
	if (strlen(name) >= NAME_MAX_LEN || strlen(path) >= PATH_MAX_LEN)
		return (b1_fail(name, g_st_accent[a], "name or path too long"));
	raw = calloc(1, sizeof(*raw));
	if (raw == NULL)
		return (b1_fail(name, g_st_accent[a], "out of memory"));
	err = theme_parse(g_text, (size_t)n, raw);
	if (err != ERR_OK)
	{
		free(raw);
		return (b1_fail(name, g_st_accent[a], err == ERR_NOT_BUILT
			? "theme_parse: core/theme not built" : "theme_parse failed"));
	}
	memcpy(raw->name, name, strlen(name) + 1);
	memcpy(raw->source, path, strlen(path) + 1);
	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	err = scheme_build(raw, a, &g_s.scheme[0]);
	free(raw);
	if (err != ERR_OK)
		return (b1_fail(name, g_st_accent[a], "scheme_build failed"));
	if (!st_json(&g_s, g_json, sizeof(g_json) - 1, &len))
		return (b1_fail(name, g_st_accent[a], "scheme_json set full"));
	g_json[len++] = '\n';
	snprintf(path, sizeof(path), "%s/%s.json", refdir, name);
	n = b1_read(path, g_want, sizeof(g_want));
	if (n < 0)
		return (b1_fail(name, g_st_accent[a], "no gcs reference file"));
	if ((size_t)n != len || memcmp(g_want, g_json, len) != 0)
	{
		b1_fail(name, g_st_accent[a], "JSON differs from gcs's");
		if (g_shown <= MAX_SHOWN)
			fprintf(stderr, "  got:  %.*s  want: %.*s", (int)len, g_json,
				(int)n, g_want);
		return (1);
	}
	return (0);
}

int	main(void)
{
	const char		*themes;
	char			refdir[PATH_MAX_LEN];
	char			path[PATH_MAX_LEN + NAME_MAX_LEN + 2];
	DIR				*d;
	struct dirent	*e;
	struct stat		sb;
	int				a;
	int				count;

	if (getenv("HW_GCS") == NULL || getenv("HW_TESTLIB") == NULL
		|| getenv("PYTHON3") == NULL || getenv("HW_THEMES") == NULL)
		hw_skip("HW_GCS, HW_TESTLIB, PYTHON3 or HW_THEMES not set");
	snprintf(path, sizeof(path), "%s/gcs", getenv("HW_GCS"));
	if (stat(path, &sb) != 0 || !S_ISDIR(sb.st_mode))
		hw_skip("no gcs (HW_GCS)");
	hw_session_begin();
	st_need_built();
	themes = getenv("HW_THEMES");
	count = 0;
	for (a = 0; a < ACCENT_COUNT; a++)
	{
		b1_ref(g_st_accent[a], refdir, sizeof(refdir));
		d = opendir(themes);
		if (d == NULL)
			hw_skip("no HW_THEMES folder");
		while ((e = readdir(d)) != NULL)
		{
			snprintf(path, sizeof(path), "%s/%s", themes, e->d_name);
			if (stat(path, &sb) != 0 || !S_ISREG(sb.st_mode))
				continue ;
			b1_theme(themes, e->d_name, (t_accent)a, refdir);
			count++;
		}
		closedir(d);
	}
	HW_CHECK(count > 0, "B1 found no themes in HW_THEMES");
	printf("B1: %d theme x accent cases, %d failed\n", count, g_hw_failed);
	return (hw_done());
}
