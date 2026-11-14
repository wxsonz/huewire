/* B4: bad syntax is ERR_BAD_INPUT with one line "config.toml:<line>: ..."
** and the defaults in out. core/config/CONTRACT.md */
#include "config_test.h"

int	main(void)
{
	hw_session_begin();
	CFG_BAD("accent = \"red\"\nkde_side = \"light\"\nx =\n", 3, NULL);
	CFG_BAD("= 1\n", 1, NULL);
	CFG_BAD("# c\nx \"y\"\n", 2, NULL);
	CFG_BAD("x\n", 1, NULL);
	CFG_BAD("a$b = 1\n", 1, NULL);
	CFG_BAD("x = \"abc\n", 1, NULL);
	CFG_BAD("x = 'abc\n", 1, NULL);
	CFG_BAD("x = abc\n", 1, NULL);
	CFG_BAD("x = True\n", 1, NULL);
	CFG_BAD("x = 1 2\n", 1, NULL);
	CFG_BAD("x = \"a\" \"b\"\n", 1, NULL);
	CFG_BAD("x = [1, 2\n", 0, NULL);
	CFG_BAD("x = [1,, 2]\n", 1, NULL);
	CFG_BAD("x = { a = 1\n", 1, NULL);
	CFG_BAD("x = { a = 1, }\n", 1, NULL);
	CFG_BAD("ok = 1\nt = { a = 1,\n  b = 2 }\n", 0, NULL);
	CFG_BAD("[table\n", 1, NULL);
	CFG_BAD("[[aot]\n", 1, NULL);
	CFG_BAD("[]\n", 1, NULL);
	CFG_BAD("x = 1\n\n\n\"unterminated = 1\n", 4, NULL);
	CFG_BAD("x = \"\\q\"\n", 1, NULL);
	CFG_BAD("claude_accounts = { \"~/a\" \"red\" }\n", 1, NULL);
	return (hw_done());
}
