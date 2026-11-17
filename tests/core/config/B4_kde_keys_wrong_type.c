/* B4: kde_panel_shadow or kde_wallpaper with a string, an integer, an array
** or a table value, or set twice, is ERR_BAD_INPUT with one
** config.toml:<line>: line naming the key, and out holds the defaults.
** core/config/CONTRACT.md */
#include "config_test.h"

#define BAD(s, line, key) CFG_BAD((s), (line), (key))

int	main(void)
{
	hw_session_begin();
	BAD("kde_panel_shadow = \"false\"\n", 1, "kde_panel_shadow");
	BAD("kde_panel_shadow = 'true'\n", 1, "kde_panel_shadow");
	BAD("kde_panel_shadow = 0\n", 1, "kde_panel_shadow");
	BAD("kde_panel_shadow = [true]\n", 1, "kde_panel_shadow");
	BAD("kde_panel_shadow = {}\n", 1, "kde_panel_shadow");
	BAD("kde_wallpaper = \"true\"\n", 1, "kde_wallpaper");
	BAD("kde_wallpaper = ''\n", 1, "kde_wallpaper");
	BAD("kde_wallpaper = 1\n", 1, "kde_wallpaper");
	BAD("kde_wallpaper = []\n", 1, "kde_wallpaper");
	BAD("kde_wallpaper = { on = true }\n", 1, "kde_wallpaper");
	BAD("accent = \"red\"\n# c\nkde_wallpaper = \"yes\"\n", 3,
		"kde_wallpaper");
	/* a good value before the bad key is dropped with the rest */
	BAD("kde_panel_shadow = false\nkde_wallpaper = 1\n", 2, "kde_wallpaper");
	BAD("kde_wallpaper = true\nkde_panel_shadow = 1\n", 2,
		"kde_panel_shadow");
	/* set twice */
	BAD("kde_panel_shadow = false\nkde_panel_shadow = false\n", 2,
		"kde_panel_shadow");
	BAD("kde_wallpaper = true\n\"kde_wallpaper\" = false\n", 2,
		"kde_wallpaper");
	return (hw_done());
}
