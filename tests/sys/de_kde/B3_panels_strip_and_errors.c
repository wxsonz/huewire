/* B3: de_kde_panels finds panel-background.svgz across XDG_DATA_DIRS,
** strips each via panelsvg_strip, leaves missing ones NULL/0, propagates
** refused svgz errors and ERR_NO_SPACE when buf is full.
** sys/de_kde/CONTRACT.md */
#include "de_kde_test.h"

static char	g_work[PANELSVG_WORK_MIN];
static char	g_out[16384];
static char	g_want[4096];
static char	g_gz[2][4096];
static size_t	g_gz_len[2];

static void	make_panel_svgz(const char *root, const char *panel_dir,
			const char *gz, size_t gz_len)
{
	char	dir[DK_PATH_LEN];
	char	path[PATH_MAX_LEN];

	snprintf(dir, sizeof(dir), "%s/plasma/desktoptheme/default/%s",
		root, panel_dir);
	dk_mkdir_p(dir);
	snprintf(path, sizeof(path), "%s/panel-background.svgz", dir);
	dk_write_bytes(path, gz, gz_len, 0644);
}

static void	check_strip_eq(const char *label, const char *gz, size_t gz_len,
			const char *got, size_t got_len)
{
	t_text	work;
	t_text	want;
	t_err	err;

	work = text_init(g_work, sizeof(g_work));
	want = text_init(g_want, sizeof(g_want));
	err = panelsvg_strip(gz, gz_len, &work, &want);
	HW_CHECK(err == ERR_OK, label);
	HW_CHECK(got != NULL, label);
	HW_CHECK(got_len == want.len, label);
	if (got != NULL && got_len == want.len)
		HW_CHECK(memcmp(got, want.data, want.len) == 0, label);
}

int	main(void)
{
	static const char	*SVG0 =
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"<defs><linearGradient id=\"shadow-keep\"/></defs>"
		"<rect id=\"shadow-drop\" width=\"10\" height=\"10\"/>"
		"<rect id=\"center\" width=\"10\" height=\"10\"/>"
		"</svg>";
	static const char	*SVG2 =
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"<g id=\"shadow-top\"><path id=\"p\"/></g>"
		"<g id=\"keep\"/>"
		"</svg>";
	char		d1[DK_PATH_LEN];
	char		d2[DK_PATH_LEN];
	char		dirs[2 * DK_PATH_LEN + 8];
	t_text		buf;
	t_kde_in	k;
	t_err		err;
	char		small[16];

	hw_session_begin();
	g_gz_len[0] = dk_gzip(SVG0, strlen(SVG0), g_gz[0], sizeof(g_gz[0]));
	g_gz_len[1] = dk_gzip(SVG2, strlen(SVG2), g_gz[1], sizeof(g_gz[1]));
	HW_CHECK(g_gz_len[0] > 0 && g_gz_len[1] > 0, "dk_gzip");
	/* 1. none present in XDG_DATA_DIRS -> all NULL, 0, ERR_OK */
	snprintf(d1, sizeof(d1), "%s/data1", g_hw_session);
	snprintf(d2, sizeof(d2), "%s/data2", g_hw_session);
	dk_mkdir_p(d1);
	dk_mkdir_p(d2);
	snprintf(dirs, sizeof(dirs), "%s:%s", d1, d2);
	setenv("XDG_DATA_DIRS", dirs, 1);
	buf = text_init(g_out, sizeof(g_out));
	memset(&k, 0x55, sizeof(k));
	err = de_kde_panels(&buf, &k);
	HW_CHECK(err == ERR_OK, "none found returns ERR_OK");
	HW_CHECK(k.panel[0] == NULL && k.panel_len[0] == 0, "panel 0 NULL");
	HW_CHECK(k.panel[1] == NULL && k.panel_len[1] == 0, "panel 1 NULL");
	HW_CHECK(k.panel[2] == NULL && k.panel_len[2] == 0, "panel 2 NULL");
	HW_CHECK(k.panel[3] == NULL && k.panel_len[3] == 0, "panel 3 NULL");
	/* 2. two of the four (0 in d1 and d2 -> d1 wins; 2 in d2) */
	make_panel_svgz(d1, kde_panel_dir(0), g_gz[0], g_gz_len[0]);
	make_panel_svgz(d2, kde_panel_dir(0), g_gz[1], g_gz_len[1]);
	make_panel_svgz(d2, kde_panel_dir(2), g_gz[1], g_gz_len[1]);
	buf = text_init(g_out, sizeof(g_out));
	memset(&k, 0, sizeof(k));
	err = de_kde_panels(&buf, &k);
	HW_CHECK(err == ERR_OK, "two found returns ERR_OK");
	check_strip_eq("panel 0 from d1 matches panelsvg_strip",
		g_gz[0], g_gz_len[0], k.panel[0], k.panel_len[0]);
	HW_CHECK(k.panel[1] == NULL && k.panel_len[1] == 0, "panel 1 missing");
	check_strip_eq("panel 2 from d2 matches panelsvg_strip",
		g_gz[1], g_gz_len[1], k.panel[2], k.panel_len[2]);
	HW_CHECK(k.panel[3] == NULL && k.panel_len[3] == 0, "panel 3 missing");
	/* 3. buf full -> ERR_NO_SPACE */
	buf = text_init(small, sizeof(small));
	err = de_kde_panels(&buf, &k);
	HW_CHECK(err == ERR_NO_SPACE, "small buf returns ERR_NO_SPACE");
	/* 4. refused svgz (bad gzip / bad XML) -> panelsvg_strip's error */
	make_panel_svgz(d1, kde_panel_dir(1), "not-gzip-at-all-12345678", 24);
	buf = text_init(g_out, sizeof(g_out));
	err = de_kde_panels(&buf, &k);
	HW_CHECK(err == ERR_BAD_INPUT, "bad svgz returns ERR_BAD_INPUT");
	return (hw_done());
}
