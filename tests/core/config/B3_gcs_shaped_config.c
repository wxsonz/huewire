/* B3: a config written like gcs's (this test's own text) parses: accent,
** sides and accounts in order, ERR_OK. core/config/CONTRACT.md */
#include "config_test.h"

static const char	g_text[] =
	"# huewire test config, written the way gcs's config.toml is\n"
	"\n"
	"accent = \"magenta\"            # the colour of the active thing\n"
	"kde_side = \"light\"   # plasma takes the light half of a pair\n"
	"claude_side = \"dark\"\n"
	"targets = [\"tmux\", \"ghostty\", \"mako\", \"fuzzel\"]  # what to recolour\n"
	"\n"
	"# one Claude Code folder per account, each in its own colour\n"
	"claude_accounts = { \"~/.claude\" = \"cyan\", \"~/.claude-test\" = "
	"\"yellow\", \"~/work/.claude\" = \"green\" }   # in this order\n"
	"\n"
	"hermes_theme = 'auto'\n"
	"hermes_enabled = true\n"
	"hermes_width = 80\n"
	"\n"
	"[[hermes_skins]]\n"
	"home = \"~/.hermes-test\"\n"
	"skin = \"test-skin\"\n"
	"name = \"test-skin\"   # a skin of our own\n"
	"keep = [\n"
	"    \"banner\",     # the top line\n"
	"    \"status\",\n"
	"    # nothing else\n"
	"    \"prompt\",\n"
	"]\n"
	"\n"
	"[[hermes_skins]]\n"
	"home = '~/.hermes-two'\n"
	"skin = 'second'\n"
	"name = 'second'\n"
	"keep = [\"a\", \"b\",]\n";

int	main(void)
{
	t_config	c;

	hw_session_begin();
	if (!cfg_ok(g_text, &c, "gcs-shaped config"))
		return (1);
	HW_CHECK(c.accent == ACCENT_MAGENTA, "accent magenta");
	HW_CHECK(c.kde_side == SIDE_LIGHT, "kde_side light");
	HW_CHECK(c.claude_side == SIDE_DARK, "claude_side dark");
	HW_CHECK(c.naccounts == 3, "three accounts");
	HW_CHECK(strcmp(c.account[0].dir, "~/.claude") == 0
		&& c.account[0].colour == ACCENT_CYAN, "account 1: ~/.claude cyan");
	HW_CHECK(strcmp(c.account[1].dir, "~/.claude-test") == 0
		&& c.account[1].colour == ACCENT_YELLOW,
		"account 2: ~/.claude-test yellow");
	HW_CHECK(strcmp(c.account[2].dir, "~/work/.claude") == 0
		&& c.account[2].colour == ACCENT_GREEN,
		"account 3: ~/work/.claude green");
	return (hw_done());
}
