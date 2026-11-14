/* B4: forms outside the subset (dotted keys, floats, dates, multi-line
** strings) are ERR_BAD_INPUT, one error line at the right line, defaults.
** core/config/CONTRACT.md */
#include "config_test.h"

int	main(void)
{
	hw_session_begin();
	CFG_BAD("a.b = 1\n", 1, NULL);
	CFG_BAD("x = 1\naccent.name = \"red\"\n", 2, NULL);
	CFG_BAD("\"a\".b = 1\n", 1, NULL);
	CFG_BAD("t = { a.b = 1 }\n", 1, NULL);
	CFG_BAD("x = 1.5\n", 1, NULL);
	CFG_BAD("x = 1e3\n", 1, NULL);
	CFG_BAD("x = -0.25\n", 1, NULL);
	CFG_BAD("x = inf\n", 1, NULL);
	CFG_BAD("x = nan\n", 1, NULL);
	CFG_BAD("a = [1, 2.0]\n", 1, NULL);
	CFG_BAD("d = 1979-05-27\n", 1, NULL);
	CFG_BAD("d = 1979-05-27T07:32:00Z\n", 1, NULL);
	CFG_BAD("t = 07:32:00\n", 1, NULL);
	CFG_BAD("s = \"\"\"one\ntwo\"\"\"\n", 1, NULL);
	CFG_BAD("s = '''one\ntwo'''\n", 1, NULL);
	CFG_BAD("ok = 1\ns = \"\"\"one line\"\"\"\n", 2, NULL);
	CFG_BAD("[hermes_skins]\nkeep = [\n  1.5,\n]\n", 3, NULL);
	return (hw_done());
}
