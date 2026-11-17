/* B6 (B3/config for nvim): nvim_tier1 = false in config.toml reaches
** the render: on a tier-1 theme ("Gruvbox Dark" from $HW_THEMES), the
** palette differs from the tier1-on run and matches nvim_render with
** nvim_tier1 = false. */
#include "nvim_test.h"

int	main(void)
{
	t_config	c_on;
	t_config	c_off;
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	char		*rbuf;
	char		*pal_on;
	char		*pal_off;
	size_t		len_on;
	size_t		len_off;
	char		pal_path[PATH_MAX_LEN];
	char		want[PATH_MAX_LEN + 64];
	ino_t		ino[RENDER_FILES_MAX];

	hw_session_begin();
	s = at_nvim_theme("Gruvbox Dark");
	c_on = at_nvim_cfg(true);
	c_off = at_nvim_cfg(false);
	at_write_config("nvim_tier1 = true\n");
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_OK,
		"first apply_run (nvim_tier1 = true) is not ERR_OK");
	at_npath_cfg(pal_path, sizeof(pal_path), "nvim/lua/huewire_palette.lua");
	pal_on = at_read(pal_path, &len_on);
	HW_CHECK(pal_on != NULL, "huewire_palette.lua not written on tier1-on run");
	rbuf = at_crender(nvim_render, "nvim_render", &s, &c_on, &r);
	if (rbuf == NULL)
	{
		free(pal_on);
		return (hw_done());
	}
	HW_CHECK(r.nfiles == 3, "the test's nvim_render did not give 3 files");
	HW_CHECK(at_on_disk(&r), "tier1-on files are not nvim_render's bytes");
	at_age_all(&r, ino);
	free(rbuf);
	at_write_config("nvim_tier1 = false\n");
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_OK,
		"second apply_run (nvim_tier1 = false) is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	pal_off = at_read(pal_path, &len_off);
	HW_CHECK(pal_off != NULL, "huewire_palette.lua missing on tier1-off run");
	HW_CHECK(pal_on != NULL && pal_off != NULL
		&& (len_on != len_off || memcmp(pal_on, pal_off, len_on) != 0),
		"nvim_tier1 = false did not change the tier-1 theme's palette");
	rbuf = at_crender(nvim_render, "nvim_render", &s, &c_off, &r);
	if (rbuf != NULL)
	{
		at_wrote_lines(&r, 0x1u, want, sizeof(want));
		HW_CHECK(at_same(t.log.out.data, want, "out"),
			"out is not huewire_palette.lua's wrote line only");
		HW_CHECK(!at_untouched(render_path(&r, 0), ino[0]),
			"huewire_palette.lua was not rewritten");
		HW_CHECK(at_untouched(render_path(&r, 1), ino[1]),
			"huewire.lua was rewritten");
		HW_CHECK(at_untouched(render_path(&r, 2), ino[2]),
			"nvim-stamp was rewritten");
		HW_CHECK(at_on_disk(&r),
			"files on disk are not nvim_render's with nvim_tier1 = false");
		free(rbuf);
	}
	free(pal_on);
	free(pal_off);
	return (hw_done());
}
