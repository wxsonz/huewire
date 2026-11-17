/* B3: a config written like gcs's (with comments and a targets line)
** parses targets in order alongside the rest, ERR_OK.
** core/config/CONTRACT.md */
#include "config_test.h"

static const char	g_text[] =
	"# gcs config\n"
	"accent = \"magenta\"            # the colour of the active thing\n"
	"kde_side = \"light\"   # plasma takes the light half of a pair\n"
	"claude_side = \"dark\"\n"
	"targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\"]"
	"  # what to recolour\n"
	"claude_accounts = { \"~/.claude\" = \"cyan\" }  # one account\n";

int	main(void)
{
	t_config	c;

	hw_session_begin();
	if (!cfg_ok(g_text, &c, "gcs-shaped targets"))
		return (1);
	HW_CHECK(c.ntargets == 4, "four targets");
	HW_CHECK(strcmp(c.target[0], "tmux") == 0
		&& strcmp(c.target[1], "ghostty") == 0
		&& strcmp(c.target[2], "mako") == 0
		&& strcmp(c.target[3], "fuzzel") == 0,
		"targets in order");
	HW_CHECK(c.accent == ACCENT_MAGENTA && c.kde_side == SIDE_LIGHT
		&& c.claude_side == SIDE_DARK, "other top-level keys");
	HW_CHECK(c.naccounts == 1
		&& strcmp(c.account[0].dir, "~/.claude") == 0
		&& c.account[0].colour == ACCENT_CYAN, "claude account");
	return (hw_done());
}
