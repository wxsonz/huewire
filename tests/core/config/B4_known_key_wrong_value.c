/* B4: a known top-level key with a wrong value or type is ERR_BAD_INPUT,
** the error line names the key, and out holds the defaults.
** core/config/CONTRACT.md */
#include "config_test.h"

int	main(void)
{
	hw_session_begin();
	CFG_BAD("accent = \"purple\"\n", 1, "accent");
	CFG_BAD("accent = \"Blue\"\n", 1, "accent");
	CFG_BAD("accent = \"\"\n", 1, "accent");
	CFG_BAD("accent = \"blue \"\n", 1, "accent");
	CFG_BAD("accent = 3\n", 1, "accent");
	CFG_BAD("accent = true\n", 1, "accent");
	CFG_BAD("accent = [\"red\"]\n", 1, "accent");
	CFG_BAD("accent = { red = 1 }\n", 1, "accent");
	CFG_BAD("x = 1\nkde_side = \"single\"\n", 2, "kde_side");
	CFG_BAD("kde_side = \"Dark\"\n", 1, "kde_side");
	CFG_BAD("kde_side = false\n", 1, "kde_side");
	CFG_BAD("claude_side = \"red\"\n", 1, "claude_side");
	CFG_BAD("claude_side = 0\n", 1, "claude_side");
	CFG_BAD("claude_accounts = \"~/.claude\"\n", 1, "claude_accounts");
	CFG_BAD("claude_accounts = [\"~/.claude\"]\n", 1, "claude_accounts");
	CFG_BAD("claude_accounts = true\n", 1, "claude_accounts");
	CFG_BAD("claude_accounts = { \"~/a\" = \"pink\" }\n", 1,
		"claude_accounts");
	CFG_BAD("claude_accounts = { \"~/a\" = 1 }\n", 1, "claude_accounts");
	CFG_BAD("claude_accounts = { \"~/a\" = \"red\", \"~/b\" = { c = 1 } }\n",
		1, "claude_accounts");
	/* settings before the bad key are dropped */
	CFG_BAD("accent = \"red\"\nkde_side = \"light\"\nclaude_accounts = "
		"{ \"~/a\" = \"green\" }\nclaude_side = \"grey\"\n", 4,
		"claude_side");
	return (hw_done());
}
