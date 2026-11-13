/* B3: a raw theme with nothing set builds gcs's defaults: bg #000000, fg
** #ffffff, the xterm palette, and the rest derived. The golden files are
** gcs's scheme of a theme file with no colour lines, one per accent, with
** theme_name and source set to this test's. core/scheme/CONTRACT.md */
#include "scheme_test.h"

static char		g_json[ST_JSON_CAP];
static t_schemes	g_s;
static t_raw		g_raw;

static const t_rgb	g_xterm[ANSI_COUNT] = {
	{0x00, 0x00, 0x00}, {0xcd, 0x00, 0x00}, {0x00, 0xcd, 0x00},
	{0xcd, 0xcd, 0x00}, {0x00, 0x00, 0xee}, {0xcd, 0x00, 0xcd},
	{0x00, 0xcd, 0xcd}, {0xe5, 0xe5, 0xe5}, {0x7f, 0x7f, 0x7f},
	{0xff, 0x00, 0x00}, {0x00, 0xff, 0x00}, {0xff, 0xff, 0x00},
	{0x5c, 0x5c, 0xff}, {0xff, 0x00, 0xff}, {0x00, 0xff, 0xff},
	{0xff, 0xff, 0xff}
};

static int	b3_is(t_rgb c, uint8_t r, uint8_t g, uint8_t b)
{
	return (c.r == r && c.g == g && c.b == b);
}

static void	b3_accent(t_accent a)
{
	char		golden[64];
	char		path[PATH_MAX_LEN];
	char		msg[128];
	size_t		len;
	t_scheme	*sc;
	int			i;

	memset(&g_raw, 0xa5, sizeof(g_raw));
	memset(g_raw.has_ansi, 0, sizeof(g_raw.has_ansi));
	memset(g_raw.has_slot, 0, sizeof(g_raw.has_slot));
	snprintf(g_raw.name, sizeof(g_raw.name), "B3 empty");
	snprintf(g_raw.source, sizeof(g_raw.source), "/nonexistent/B3 empty");
	memset(&g_s, 0, sizeof(g_s));
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	sc = &g_s.scheme[0];
	snprintf(msg, sizeof(msg), "B3 scheme_build ERR_OK (%s)", g_st_accent[a]);
	HW_CHECK(scheme_build(&g_raw, a, sc) == ERR_OK, msg);
	snprintf(msg, sizeof(msg), "B3 bg #000000, fg #ffffff (%s)", g_st_accent[a]);
	HW_CHECK(b3_is(sc->role[ROLE_BG], 0, 0, 0)
		&& b3_is(sc->role[ROLE_FG], 0xff, 0xff, 0xff), msg);
	for (i = 0; i < ANSI_COUNT; i++)
	{
		snprintf(msg, sizeof(msg), "B3 ansi[%d] is xterm's (%s)", i,
			g_st_accent[a]);
		HW_CHECK(b3_is(sc->ansi[i], g_xterm[i].r, g_xterm[i].g,
			g_xterm[i].b), msg);
	}
	snprintf(golden, sizeof(golden), "B3_empty_raw.%s.json", g_st_accent[a]);
	st_path(path, sizeof(path), __FILE__, golden);
	snprintf(msg, sizeof(msg), "B3 JSON is gcs's (%s)", g_st_accent[a]);
	if (!st_json(&g_s, g_json, sizeof(g_json), &len)
		|| !hw_golden(path, g_json, len))
	{
		fprintf(stderr, "  got: %.*s\n", (int)len, g_json);
		HW_CHECK(0, msg);
	}
}

int	main(void)
{
	int	a;

	hw_session_begin();
	st_need_built();
	for (a = 0; a < ACCENT_COUNT; a++)
		b3_accent((t_accent)a);
	return (hw_done());
}
