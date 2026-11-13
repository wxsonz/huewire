/* B2: a pair (LIGHT, DARK) is written {"dark": ..., "light": ...} (sorted
** keys) with ", " and ": " separators, like every object. The schemes are
** made by hand here (not built), so this tests scheme_json alone; the
** golden files are json.dumps(..., sort_keys=True) of the same dicts.
** core/scheme/CONTRACT.md */
#include "scheme_test.h"

static char		g_json[ST_JSON_CAP];
static t_schemes	g_s;

/* every colour different, from a seed, so a swapped key shows */
static void	b2_fill(t_scheme *sc, const char *name, const char *source,
	bool dark, int seed)
{
	int	i;

	memset(sc, 0, sizeof(*sc));
	snprintf(sc->theme_name, sizeof(sc->theme_name), "%s", name);
	snprintf(sc->source, sizeof(sc->source), "%s", source);
	sc->is_dark = dark;
	for (i = 0; i < ANSI_COUNT; i++)
		sc->ansi[i] = (t_rgb){(uint8_t)(seed + i), (uint8_t)(16 * i),
			(uint8_t)(255 - i)};
	for (i = 0; i < ROLE_COUNT; i++)
		sc->role[i] = (t_rgb){(uint8_t)(seed + 100 + i),
			(uint8_t)(9 * i + 1), (uint8_t)(200 - 7 * i)};
}

static void	b2_check(const char *golden, const char *what)
{
	char	path[PATH_MAX_LEN];
	size_t	len;

	st_path(path, sizeof(path), __FILE__, golden);
	if (!st_json(&g_s, g_json, sizeof(g_json), &len))
	{
		HW_CHECK(0, what);
		return ;
	}
	if (!hw_golden(path, g_json, len))
	{
		fprintf(stderr, "  got: %.*s\n", (int)len, g_json);
		HW_CHECK(0, what);
	}
}

int	main(void)
{
	hw_session_begin();
	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 2;
	g_s.side[0] = SIDE_LIGHT;
	g_s.side[1] = SIDE_DARK;
	b2_fill(&g_s.scheme[0], "B2 Light", "/nonexistent/b2/B2 Light",
		false, 1);
	b2_fill(&g_s.scheme[1], "B2 \"Dark\" \\ one", "/nonexistent/b2/dark",
		true, 50);
	b2_check("B2_pair.json", "B2 pair is {\"dark\": ..., \"light\": ...}");
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	b2_check("B2_single.json", "B2 single is {\"single\": ...}");
	return (hw_done());
}
