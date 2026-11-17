/* B2: kde_panel_shadow and kde_wallpaper = true / false at the top level
** set them, each on its own (bare or quoted key). core/config/CONTRACT.md */
#include "config_test.h"

static int	kde_is(const t_config *c, int shadow, int wallpaper)
{
	return (cfg_byte(&c->kde_panel_shadow) == shadow
		&& cfg_byte(&c->kde_wallpaper) == wallpaper);
}

int	main(void)
{
	t_config	c;

	hw_session_begin();
	HW_CHECK(cfg_ok("kde_panel_shadow = false\n", &c, "shadow false")
		&& kde_is(&c, 0, 0), "kde_panel_shadow = false sets only it");
	HW_CHECK(cfg_ok("kde_panel_shadow = true\n", &c, "shadow true")
		&& kde_is(&c, 1, 0), "kde_panel_shadow = true");
	HW_CHECK(cfg_ok("kde_wallpaper = true\n", &c, "wallpaper true")
		&& kde_is(&c, 1, 1), "kde_wallpaper = true sets only it");
	HW_CHECK(cfg_ok("kde_wallpaper = false\n", &c, "wallpaper false")
		&& kde_is(&c, 1, 0), "kde_wallpaper = false");
	HW_CHECK(cfg_ok("kde_panel_shadow = false\nkde_wallpaper = true\n", &c,
			"both") && kde_is(&c, 0, 1), "both set together");
	HW_CHECK(cfg_ok("\"kde_panel_shadow\" = false\n\"kde_wallpaper\" = true\n",
			&c, "quoted") && kde_is(&c, 0, 1), "quoted keys set them");
	if (cfg_ok("accent = \"cyan\"\nkde_wallpaper = true\nkde_side = \"light\"\n"
			"nvim_tier1 = false\n", &c, "with other keys"))
	{
		HW_CHECK(kde_is(&c, 1, 1), "kde_wallpaper true among others");
		HW_CHECK(c.accent == ACCENT_CYAN && c.kde_side == SIDE_LIGHT
			&& cfg_byte(&c.nvim_tier1) == 0, "the other keys still set");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("t = { kde_panel_shadow = false, kde_wallpaper = true }\n",
			&c, "inline table") && kde_is(&c, 1, 0),
		"inside an inline table they are ignored");
	return (hw_done());
}
