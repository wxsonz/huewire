/* B3: the shape of the human's real gcs config parses: the two kde keys
** with comments after them, among its other keys. core/config/CONTRACT.md */
#include "config_test.h"

static const char	g_text[] =
	"# gcs config\n"
	"accent = \"green\"\n"
	"kde_side = \"dark\"\n"
	"kde_panel_shadow = false   # flat panels, no Breeze shadow\n"
	"kde_wallpaper = true       # recolour the wallpaper too\n"
	"nvim_tier1 = true\n"
	"claude_accounts = { \"~/.claude\" = \"cyan\" }  # one account\n";

int	main(void)
{
	t_config	c;

	hw_session_begin();
	if (!cfg_ok(g_text, &c, "gcs kde keys"))
		return (1);
	HW_CHECK(cfg_byte(&c.kde_panel_shadow) == 0, "kde_panel_shadow false");
	HW_CHECK(cfg_byte(&c.kde_wallpaper) == 1, "kde_wallpaper true");
	HW_CHECK(c.accent == ACCENT_GREEN && c.kde_side == SIDE_DARK
		&& cfg_byte(&c.nvim_tier1) == 1, "the other keys set");
	HW_CHECK(c.naccounts == 1 && strcmp(c.account[0].dir, "~/.claude") == 0
		&& c.account[0].colour == ACCENT_CYAN, "the account");
	return (hw_done());
}
