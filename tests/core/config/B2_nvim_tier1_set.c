/* B2: nvim_tier1 = true / false at the top level sets it (bare or quoted
** key); under a [table] or [[array of tables]] header, or inside an
** inline table, it is ignored. core/config/CONTRACT.md */
#include "nvim_test.h"

int	main(void)
{
	t_config	c;

	hw_session_begin();
	HW_CHECK(cfg_ok("nvim_tier1 = false\n", &c, "false")
		&& cfg_tier1_byte(&c) == 0, "nvim_tier1 = false sets it false");
	HW_CHECK(cfg_ok("nvim_tier1 = true\n", &c, "true")
		&& cfg_tier1_byte(&c) == 1, "nvim_tier1 = true sets it true");
	HW_CHECK(cfg_ok("\"nvim_tier1\" = false\n", &c, "quoted key")
		&& cfg_tier1_byte(&c) == 0, "a quoted key sets it");
	HW_CHECK(cfg_ok("nvim_tier1 = false # tier 2\n", &c, "comment after")
		&& cfg_tier1_byte(&c) == 0, "a comment after the value");
	if (cfg_ok("accent = \"cyan\"\nnvim_tier1 = false\n"
			"claude_side = \"light\"\n", &c, "with other keys"))
	{
		HW_CHECK(cfg_tier1_byte(&c) == 0, "nvim_tier1 false among others");
		HW_CHECK(c.accent == ACCENT_CYAN && c.claude_side == SIDE_LIGHT
			&& c.kde_side == SIDE_DARK && c.naccounts == 1
			&& c.account[0].colour == ACCENT_CYAN,
			"the other keys still set");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("[table]\nnvim_tier1 = false\n", &c, "[table]")
		&& cfg_tier1_byte(&c) == 1, "under [table] it is ignored");
	HW_CHECK(cfg_ok("nvim_tier1 = false\n[table]\nnvim_tier1 = true\n", &c,
			"top then [table]") && cfg_tier1_byte(&c) == 0,
		"[table]'s value does not override the top-level one");
	HW_CHECK(cfg_ok("[table]\nnvim_tier1 = \"no\"\n", &c, "[table] string")
		&& cfg_tier1_byte(&c) == 1,
		"under [table] a wrong type is ignored too");
	HW_CHECK(cfg_ok("[[hermes_skins]]\nnvim_tier1 = false\n", &c, "[[aot]]")
		&& cfg_tier1_byte(&c) == 1, "under [[aot]] it is ignored");
	HW_CHECK(cfg_ok("t = { nvim_tier1 = false }\n", &c, "inline table")
		&& cfg_tier1_byte(&c) == 1, "inside an inline table it is ignored");
	return (hw_done());
}
