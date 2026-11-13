/* B1: for every theme file in $HW_THEMES, the colours and which are set
** equal gcs's parse_lines of the same text (tests/lib/gcs_ref.py parse). */
#include "theme_test.h"
#include <dirent.h>
#include <sys/wait.h>

#define MAX_FILE (1 << 20)
#define JSON_MAX 4096

static char	g_text[MAX_FILE + 1];
static char	g_python[PATH_MAX_LEN];
static char	g_ref[PATH_MAX_LEN];

/* key, then the colour as "#rrggbb", at the end of buf */
static void	json_add(char *buf, size_t *len, const char *key, t_rgb c)
{
	*len += (size_t)snprintf(buf + *len, JSON_MAX - *len,
		"%s\"#%02x%02x%02x\"", key, c.r, c.g, c.b);
}

/* the t_raw as gcs_ref.py prints parse_lines: json.dumps(sort_keys=True) */
static void	raw_json(const t_raw *raw, char *buf)
{
	static const struct { const char *key; t_slot slot; } keys[] = {
		{"bg", SLOT_BG}, {"cursor", SLOT_CURSOR},
		{"cursor_text", SLOT_CURSOR_TEXT}, {"fg", SLOT_FG},
		{"sel_bg", SLOT_SEL_BG}, {"sel_fg", SLOT_SEL_FG}};
	size_t		len;
	int			i;
	int			first;
	char		key[64];

	len = (size_t)snprintf(buf, JSON_MAX, "{\"ansi\": {");
	first = 1;
	for (i = 0; i < ANSI_COUNT; i++)
	{
		if (!raw->has_ansi[i])
			continue ;
		snprintf(key, sizeof(key), "%s\"%d\": ", first ? "" : ", ", i);
		json_add(buf, &len, key, raw->ansi[i]);
		first = 0;
	}
	len += (size_t)snprintf(buf + len, JSON_MAX - len, "}");
	for (i = 0; i < (int)(sizeof(keys) / sizeof(keys[0])); i++)
	{
		if (!raw->has_slot[keys[i].slot])
			continue ;
		snprintf(key, sizeof(key), ", \"%s\": ", keys[i].key);
		json_add(buf, &len, key, raw->slot[keys[i].slot]);
	}
	snprintf(buf + len, JSON_MAX - len, "}");
}

/* "$PYTHON3 -I gcs_ref.py parse <path>", its first line into buf; the
** exit status as the shell gives it */
static int	gcs_parse(const char *path, char *buf)
{
	char	cmd[3 * PATH_MAX_LEN];
	size_t	n;
	size_t	i;
	FILE	*p;
	int		st;

	n = (size_t)snprintf(cmd, sizeof(cmd), "'%s' -I '%s' parse '", g_python, g_ref);
	for (i = 0; path[i] && n + 8 < sizeof(cmd); i++)
	{
		if (path[i] == '\'')
			n += (size_t)snprintf(cmd + n, sizeof(cmd) - n, "'\\''");
		else
			cmd[n++] = path[i];
	}
	snprintf(cmd + n, sizeof(cmd) - n, "'");
	buf[0] = '\0';
	p = popen(cmd, "r");
	if (p == NULL)
		return (-1);
	if (fgets(buf, JSON_MAX, p) == NULL)
		buf[0] = '\0';
	buf[strcspn(buf, "\n")] = '\0';
	while (fgetc(p) != EOF)
		;
	st = pclose(p);
	return (WIFEXITED(st) ? WEXITSTATUS(st) : -1);
}

static size_t	read_file(const char *path)
{
	FILE	*f;
	size_t	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return ((size_t)-1);
	n = fread(g_text, 1, MAX_FILE + 1, f);
	fclose(f);
	return (n);
}

/* HW_GCS's default lives under the real HOME: fix it before the session */
static void	setup_env(void)
{
	const char	*v;
	const char	*home;
	char		gcs[PATH_MAX_LEN];

	v = getenv("PYTHON3");
	snprintf(g_python, sizeof(g_python), "%s", v && *v ? v : "python3");
	v = getenv("HW_TESTLIB");
	snprintf(g_ref, sizeof(g_ref), "%s/gcs_ref.py",
		v && *v ? v : "tests/lib");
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

static int	by_name(const struct dirent **a, const struct dirent **b)
{
	return (strcmp((*a)->d_name, (*b)->d_name));
}

int	main(void)
{
	const char		*dir;
	struct dirent	**ents;
	int				count;
	int				i;
	int				done;
	char			path[PATH_MAX_LEN];
	char			want[JSON_MAX];
	char			got[JSON_MAX];
	char			msg[3 * JSON_MAX];
	struct stat		sb;
	size_t			len;
	t_raw			raw;
	t_err			rc;
	int				st;

	setup_env();
	hw_session_begin();
	dir = getenv("HW_THEMES");
	if (dir == NULL || *dir == '\0')
		dir = "/usr/share/ghostty/themes";
	count = scandir(dir, &ents, NULL, by_name);
	if (count < 0)
		hw_skip("no theme folder (HW_THEMES)");
	done = 0;
	rc = ERR_OK;
	for (i = 0; i < count; i++)
	{
		snprintf(path, sizeof(path), "%s/%s", dir, ents[i]->d_name);
		if (stat(path, &sb) != 0 || !S_ISREG(sb.st_mode))
			continue ;
		st = gcs_parse(path, want);
		if (st == 77)
			hw_skip("gcs_ref.py: no gcs (HW_GCS)");
		HW_CHECK(st == 0 && want[0] == '{', "gcs_ref.py parse failed");
		len = read_file(path);
		HW_CHECK(len != (size_t)-1 && len <= MAX_FILE, "theme file unreadable");
		tt_fresh(&raw);
		rc = theme_parse(g_text, len, &raw);
		if (rc == ERR_NOT_BUILT)
		{
			HW_CHECK(0, "theme_parse: not built (ERR_NOT_BUILT)");
			break ;
		}
		raw_json(&raw, got);
		snprintf(msg, sizeof(msg), "%s:\n  got  %s\n  want %s",
			ents[i]->d_name, got, want);
		HW_CHECK(rc == ERR_OK && strcmp(got, want) == 0, msg);
		HW_CHECK(tt_kept_name(&raw), "name or source changed");
		done++;
	}
	for (i = 0; i < count; i++)
		free(ents[i]);
	free(ents);
	printf("B1: %d theme files compared with gcs\n", done);
	HW_CHECK(rc == ERR_NOT_BUILT || done > 0, "no theme files in HW_THEMES");
	return (hw_done());
}
