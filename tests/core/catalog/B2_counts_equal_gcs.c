/* B2: over every theme in $HW_THEMES (bg and side from the scheme), the
** counts per side and tint equal counts.txt, written once from gcs's colour
** maths. core/catalog/CONTRACT.md */
#include "hwtest.h"
#include "../../../core/catalog/catalog.h"
#include "../../../core/scheme/scheme.h"
#include "../../../core/theme/theme.h"
#include <dirent.h>

#define MAX_FILE (1 << 20)

static char		g_text[MAX_FILE + 1];
static uint32_t	g_count[2][TINT_COUNT];

/* the whole file into g_text; its length, or -1 */
static long	b2_read(const char *path)
{
	FILE	*f;
	size_t	n;

	f = fopen(path, "rb");
	if (f == NULL)
		return (-1);
	n = fread(g_text, 1, MAX_FILE, f);
	fclose(f);
	return ((long)n);
}

/* one theme file into g_count; 0 when it can't be built */
static int	b2_theme(const char *dir, const char *name)
{
	char		path[PATH_MAX_LEN + NAME_MAX_LEN + 2];
	static t_raw	raw;
	static t_scheme	sc;
	long		n;
	double		hue;

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	n = b2_read(path);
	if (n < 0 || strlen(name) >= NAME_MAX_LEN)
		return (0);
	memset(&raw, 0, sizeof(raw));
	if (theme_parse(g_text, (size_t)n, &raw) != ERR_OK)
		return (0);
	memcpy(raw.name, name, strlen(name) + 1);
	memcpy(raw.source, path, strlen(path) + 1);
	if (scheme_build(&raw, ACCENT_BLUE, &sc) != ERR_OK)
		return (0);
	g_count[sc.is_dark ? 0 : 1][catalog_tint(sc.role[ROLE_BG], &hue)]++;
	return (1);
}

/* counts.txt: "dark|light <tint> <n>" lines compared with g_count; # lines
** are comments */
static void	b2_compare(const char *file)
{
	FILE		*f;
	char		line[128];
	char		side[16];
	char		tint[16];
	unsigned	want;
	int			t;
	int			lines;
	char		msg[160];

	f = fopen(file, "r");
	HW_CHECK(f != NULL, "counts.txt opens");
	if (f == NULL)
		return ;
	lines = 0;
	while (fgets(line, sizeof(line), f) != NULL)
	{
		if (line[0] == '#')
			continue ;
		if (sscanf(line, "%15s %15s %u", side, tint, &want) != 3)
			continue ;
		for (t = 0; t < TINT_COUNT && strcmp(tint, catalog_tint_name(
					(t_tint)t)) != 0; t++)
			;
		HW_CHECK(t < TINT_COUNT, "counts.txt names a tint");
		if (t == TINT_COUNT)
			continue ;
		lines++;
		snprintf(msg, sizeof(msg), "%s %s: got %u, want %u", side, tint,
			g_count[strcmp(side, "dark") != 0][t], want);
		HW_CHECK(g_count[strcmp(side, "dark") != 0][t] == want, msg);
	}
	fclose(f);
	HW_CHECK(lines == 2 * TINT_COUNT, "counts.txt has every side and tint");
}

int	main(void)
{
	const char		*themes;
	DIR				*d;
	struct dirent	*e;
	int				total;
	char			file[PATH_MAX_LEN];
	char			*slash;

	themes = getenv("HW_THEMES");
	if (themes == NULL || themes[0] == '\0')
		hw_skip("HW_THEMES is not set");
	d = opendir(themes);
	if (d == NULL)
		hw_skip("no themes folder (HW_THEMES)");
	total = 0;
	for (e = readdir(d); e != NULL; e = readdir(d))
	{
		if (e->d_name[0] == '.')
			continue ;
		HW_CHECK(b2_theme(themes, e->d_name), "a theme builds");
		total++;
	}
	closedir(d);
	HW_CHECK(total > 0, "the themes folder has themes");
	snprintf(file, sizeof(file), "%s", __FILE__);
	slash = strrchr(file, '/');
	snprintf(slash ? slash + 1 : file, sizeof(file) - (size_t)(slash ?
			slash + 1 - file : 0), "counts.txt");
	b2_compare(file);
	HW_CHECK(g_count[0][TINT_WARM] + g_count[0][TINT_COOL] == 375,
		"375 dark neutrals");
	HW_CHECK(g_count[1][TINT_WARM] + g_count[1][TINT_COOL] == 141,
		"141 light neutrals");
	return (hw_done());
}
