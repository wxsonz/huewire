/* B4: a key set twice (in the same table) is ERR_BAD_INPUT naming the key,
** with the line of the second one; out holds the defaults.
** core/config/CONTRACT.md */
#include "config_test.h"

int	main(void)
{
	t_config	c;

	hw_session_begin();
	CFG_BAD("accent = \"red\"\naccent = \"red\"\n", 2, "accent");
	CFG_BAD("accent = \"red\"\n# c\naccent = \"green\"\n", 3, "accent");
	CFG_BAD("kde_side = \"light\"\nkde_side = \"dark\"\n", 2, "kde_side");
	CFG_BAD("claude_accounts = { \"~/a\" = \"red\" }\nclaude_accounts = "
		"{ \"~/b\" = \"red\" }\n", 2, "claude_accounts");
	CFG_BAD("accent = \"red\"\n\"accent\" = \"red\"\n", 2, "accent");
	CFG_BAD("other_key = 1\nother_key = 2\n", 2, "other_key");
	CFG_BAD("targets = [\"tmux\"]\ntargets = [\"yazi\"]\n", 2, "targets");
	CFG_BAD("[t]\nx = 1\nx = 2\n", 3, "x");
	CFG_BAD("[[aot]]\nname = 'a'\nname = 'b'\n", 3, "name");
	CFG_BAD("t = { a = 1, a = 2 }\n", 1, "a");
	CFG_BAD("claude_accounts = { \"~/a\" = \"red\", \"~/a\" = \"blue\" }\n",
		1, "~/a");
	/* not twice: different tables, or each [[aot]] entry */
	HW_CHECK(cfg_ok("x = 1\n[t]\nx = 1\n[u]\nx = 1\n", &c, "three tables"),
		"the same key in different tables");
	HW_CHECK(cfg_ok("[[aot]]\nx = 1\n[[aot]]\nx = 1\n", &c, "aot entries"),
		"the same key in each [[aot]] entry");
	return (hw_done());
}
