/* B2: other top-level keys, and every key under a table header (known
** names included, any value), are parsed and ignored.
** core/config/CONTRACT.md */
#include "config_test.h"

int	main(void)
{
	t_config	c;

	hw_session_begin();
	HW_CHECK(cfg_ok("targets = [\"tmux\", \"ghostty\"]\n"
			"hermes_theme = \"x\"\nhermes_on = true\nhermes_n = 3\n"
			"Accent = \"purple\"\naccents = 1\n", &c, "unknown keys")
		&& cfg_is_defaults(&c), "unknown top-level keys change nothing");
	HW_CHECK(cfg_ok("accent = \"red\"\n[table]\naccent = \"green\"\n"
			"kde_side = \"light\"\nclaude_side = \"light\"\n"
			"claude_accounts = { \"~/t\" = \"cyan\" }\n", &c, "[table]")
		&& c.accent == ACCENT_RED && c.kde_side == SIDE_DARK
		&& c.claude_side == SIDE_DARK && c.naccounts == 1
		&& strcmp(c.account[0].dir, "~/.claude") == 0
		&& c.account[0].colour == ACCENT_RED,
		"known names under [table] are ignored");
	HW_CHECK(cfg_ok("[[hermes_skins]]\naccent = \"purple\"\nkde_side = 7\n"
			"claude_accounts = \"nope\"\n[[hermes_skins]]\n"
			"accent = \"purple\"\n", &c, "[[aot]] wrong values")
		&& cfg_is_defaults(&c),
		"known names with wrong values under [[aot]] are ignored");
	HW_CHECK(cfg_ok("[t]\naccent = \"red\"\n[t2]\naccent = \"red\"\n", &c,
			"same name in two tables") && cfg_is_defaults(&c),
		"the same name in two tables is not set twice");
	HW_CHECK(cfg_ok("accent = \"red\"\n[t]\naccent = \"red\"\n", &c,
			"top and table") && c.accent == ACCENT_RED,
		"a top-level key and the same name in a table");
	HW_CHECK(cfg_ok("t = { accent = \"green\" }\n", &c, "inline table")
		&& cfg_is_defaults(&c), "accent inside an inline table is ignored");
	return (hw_done());
}
