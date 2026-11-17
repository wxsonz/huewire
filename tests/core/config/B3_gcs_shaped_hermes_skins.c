/* B3: a config written like gcs's (this test's own text) parses with its
** hermes skins: skin[0] from the top-level keys, then each
** [[hermes_skins]] element in order, ERR_OK. core/config/CONTRACT.md */
#include "hermes_test.h"

static const char	g_text[] =
	"# huewire test config, written the way gcs's config.toml is\n"
	"\n"
	"accent = \"cyan\"   # the colour of the active thing\n"
	"kde_side = \"light\"\n"
	"targets = [\"tmux\", \"ghostty\", \"hermes\"]  # what to recolour\n"
	"claude_accounts = { \"~/.claude\" = \"red\", \"~/.claude-two\" = "
	"\"green\" }   # in this order\n"
	"\n"
	"# the main hermes skin\n"
	"hermes_home = \"~/.hermes\"    # where hermes lives\n"
	"hermes_skin = 'test-main'\n"
	"hermes_keep = [\"banner\"]   # its own accent\n"
	"hermes_light_theme = \"Test Pearl\"  # companions\n"
	"hermes_dark_theme = \"Test Ink\"\n"
	"\n"
	"[[hermes_skins]]\n"
	"home = \"~/.hermes-work\"   # a second profile\n"
	"skin = \"test-work\"\n"
	"keep = [\n"
	"    \"banner\",     # the top line\n"
	"    \"status\",\n"
	"    # nothing else\n"
	"    \"prompt\",\n"
	"]\n"
	"\n"
	"[[hermes_skins]]\n"
	"skin = 'test-third'   # skin before home\n"
	"home = '/srv/hermes'\n";

static const char *const	g_none[] = {NULL};
static const char *const	g_banner[] = {"banner", NULL};
static const char *const	g_three[] = {"banner", "status", "prompt", NULL};

int	main(void)
{
	t_config	c;

	hw_session_begin();
	if (!cfg_ok(g_text, &c, "gcs-shaped config with skins"))
		return (1);
	HW_CHECK(c.accent == ACCENT_CYAN, "accent cyan");
	HW_CHECK(c.kde_side == SIDE_LIGHT && c.claude_side == SIDE_DARK, "sides");
	HW_CHECK(c.naccounts == 2
		&& strcmp(c.account[0].dir, "~/.claude") == 0
		&& c.account[0].colour == ACCENT_RED
		&& strcmp(c.account[1].dir, "~/.claude-two") == 0
		&& c.account[1].colour == ACCENT_GREEN, "two accounts in order");
	HW_CHECK(c.nskins == 3, "three skins");
	HW_CHECK(cfg_skin_is(&c, 0, "~/.hermes", "test-main", g_banner),
		"skin[0] from hermes_home/hermes_skin/hermes_keep");
	HW_CHECK(cfg_skin_is(&c, 1, "~/.hermes-work", "test-work", g_three),
		"skin[1]: the first element, keep over several lines");
	HW_CHECK(cfg_skin_is(&c, 2, "/srv/hermes", "test-third", g_none),
		"skin[2]: the second element");
	HW_CHECK(strcmp(c.hermes_light_theme, "Test Pearl") == 0
		&& strcmp(c.hermes_dark_theme, "Test Ink") == 0, "hermes themes");
	return (hw_done());
}
