/* B1: kde_panel_shadow is true and kde_wallpaper false by default:
** config_defaults, empty text, and a text that does not name them.
** core/config/CONTRACT.md */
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
	memset(&c, 0xab, sizeof(c));
	config_defaults(&c);
	HW_CHECK(kde_is(&c, 1, 0), "config_defaults: shadow true, wallpaper false");
	memset(&c, 0, sizeof(c));
	config_defaults(&c);
	HW_CHECK(kde_is(&c, 1, 0), "config_defaults over zeros: same");
	HW_CHECK(cfg_ok("", &c, "empty text") && kde_is(&c, 1, 0),
		"empty text: shadow true, wallpaper false");
	HW_CHECK(cfg_ok("# only a comment\n", &c, "comment") && kde_is(&c, 1, 0),
		"a comment: the defaults");
	HW_CHECK(cfg_ok("accent = \"red\"\nnvim_tier1 = false\n", &c, "other keys")
		&& kde_is(&c, 1, 0), "other known keys leave the kde keys alone");
	HW_CHECK(cfg_ok("kde_panel = false\nkde_wallpaper_on = true\n"
			"Kde_wallpaper = true\n", &c, "near names")
		&& kde_is(&c, 1, 0), "near names do not set them");
	HW_CHECK(cfg_ok("[table]\nkde_panel_shadow = false\nkde_wallpaper = true\n",
			&c, "[table]") && kde_is(&c, 1, 0),
		"under a [table] they are ignored");
	return (hw_done());
}
