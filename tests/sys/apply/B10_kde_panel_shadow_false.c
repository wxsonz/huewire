/* B10: kde_panel_shadow false with XDG_DATA_DIRS at a folder of small fake
** Breeze svgz files writes the stripped panel-background.svgz files into the
** slot, stays up to date on a second run, and fails cleanly on invalid svgz. */
#include "kde_test.h"

static void	write_fake_panel(const char *root, const char *pdir,
	const char *svg)
{
	char	dir[1024];
	char	path[1200];
	char	gz[4096];
	size_t	gz_len;

	snprintf(dir, sizeof(dir), "%s/plasma/desktoptheme/default/%s",
		root, pdir);
	ak_mkdir_p(dir);
	snprintf(path, sizeof(path), "%s/panel-background.svgz", dir);
	gz_len = ak_gzip(svg, strlen(svg), gz, sizeof(gz));
	HW_CHECK(gz_len > 0, "ak_gzip");
	ak_write_bytes(path, gz, gz_len, 0644);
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
	char				data_dir[600];
	char				*panel_buf;
	t_text				pt;
	t_config			cfg;
	t_kde_in			k;
	t_schemes			s;
	t_schemes			s2;
	t_tlog				t;
	t_render			r;
	char				*rbuf;
	char				want_out[AT_OUT_CAP];
	char				missing[PATH_MAX_LEN];
	char				bad_path[1024];
	ino_t				ino[RENDER_FILES_MAX];
	uint32_t			i;

	hw_session_begin();
	snprintf(data_dir, sizeof(data_dir), "%s/breeze_data", g_hw_session);
	write_fake_panel(data_dir, "widgets", SVG0);
	write_fake_panel(data_dir, "translucent/widgets", SVG2);
	setenv("XDG_DATA_DIRS", data_dir, 1);
	at_write_config("kde_panel_shadow = false\n");
	ak_put_state("BreezeDark", "Breeze");
	s = at_single(8);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "first run");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = false;
	memset(&k, 0, sizeof(k));
	snprintf(k.scheme, sizeof(k.scheme), "BreezeDark");
	snprintf(k.style, sizeof(k.style), "Breeze");
	k.slot = KDE_SLOT_A;
	panel_buf = malloc(AK_PANELS_CAP);
	if (panel_buf == NULL)
		hw_skip("test setup: no memory");
	pt = text_init(panel_buf, AK_PANELS_CAP);
	HW_CHECK(de_kde_panels(&pt, &k) == ERR_OK, "de_kde_panels");
	HW_CHECK(k.panel[0] != NULL && k.panel[2] != NULL, "panels 0,2 present");
	HW_CHECK(k.panel[1] == NULL && k.panel[3] == NULL, "panels 1,3 absent");
	rbuf = ak_render(&s, &cfg, &k, &r);
	if (rbuf != NULL)
	{
		HW_CHECK(r.nfiles == 8, "expected 8 files (4 style/colors + 2 svg + 2 cache)");
		HW_CHECK(at_on_disk(&r), "written files do not match kde_render + panels");
		ak_want_out(&r, true, want_out, sizeof(want_out));
		HW_CHECK(at_same(t.log.out.data, want_out, "out"),
			"out does not list all 8 files then both ran lines");
		snprintf(missing, sizeof(missing),
			"%s/plasma/desktoptheme/HuewireA/opaque/widgets/panel-background.svgz",
			getenv("XDG_DATA_HOME"));
		HW_CHECK(!at_exists(missing), "absent panel file was created");
		/* second run with HuewireA active is up to date */
		ak_put_state("HuewireA", "HuewireA");
		at_age_all(&r, ino);
		unlink(getenv("HUEWIRE_RECORD"));
		at_log_init(&t);
		HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK, "second run");
		HW_CHECK(at_same(t.log.out.data, "up to date\n", "second out"),
			"second run with panels not up to date");
		for (i = 0; i < r.nfiles; i++)
			HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
				"panel or slot file rewritten on second run");
		HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
			"recorded on up-to-date run");
		free(rbuf);
	}
	free(panel_buf);
	/* invalid svgz fails before writing anything to slot B */
	snprintf(bad_path, sizeof(bad_path),
		"%s/plasma/desktoptheme/default/widgets/panel-background.svgz",
		data_dir);
	ak_write_bytes(bad_path, "not gzip", 8, 0644);
	s2 = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s2, &t.log) != ERR_OK,
		"invalid svgz did not fail");
	HW_CHECK(strstr(t.log.err.data, "kde") != NULL,
		"err does not name kde");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	snprintf(missing, sizeof(missing), "%s/color-schemes/HuewireB.colors",
		getenv("XDG_DATA_HOME"));
	HW_CHECK(!at_exists(missing), "slot B was written on panels error");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"action recorded on panels error");
	return (hw_done());
}
