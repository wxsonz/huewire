/* B4: a hermes key with a wrong type is ERR_BAD_INPUT, the error line
** names the key, and out holds the defaults. core/config/CONTRACT.md */
#include "hermes_test.h"

int	main(void)
{
	hw_session_begin();
	CFG_BAD("hermes_home = 1\n", 1, "hermes_home");
	CFG_BAD("hermes_home = true\n", 1, "hermes_home");
	CFG_BAD("hermes_home = [\"~/h\"]\n", 1, "hermes_home");
	CFG_BAD("hermes_home = { a = \"b\" }\n", 1, "hermes_home");
	CFG_BAD("hermes_skin = false\n", 1, "hermes_skin");
	CFG_BAD("hermes_skin = 7\n", 1, "hermes_skin");
	CFG_BAD("hermes_skin = [\"s\"]\n", 1, "hermes_skin");
	CFG_BAD("hermes_keep = \"banner\"\n", 1, "hermes_keep");
	CFG_BAD("hermes_keep = true\n", 1, "hermes_keep");
	CFG_BAD("hermes_keep = [1, 2]\n", 1, "hermes_keep");
	CFG_BAD("hermes_keep = [\"banner\", 2]\n", 1, "hermes_keep");
	CFG_BAD("hermes_keep = [[\"banner\"]]\n", 1, "hermes_keep");
	CFG_BAD("hermes_keep = { banner = true }\n", 1, "hermes_keep");
	CFG_BAD("hermes_light_theme = 1\n", 1, "hermes_light_theme");
	CFG_BAD("hermes_light_theme = [\"Kanso Pearl\"]\n", 1,
		"hermes_light_theme");
	CFG_BAD("x = 1\nhermes_dark_theme = true\n", 2, "hermes_dark_theme");
	CFG_BAD("hermes_dark_theme = { a = 1 }\n", 1, "hermes_dark_theme");
	/* inside a [[hermes_skins]] element */
	CFG_BAD("[[hermes_skins]]\nhome = 1\nskin = \"s\"\n", 2, "home");
	CFG_BAD("[[hermes_skins]]\nhome = \"~/h\"\nskin = true\n", 3, "skin");
	CFG_BAD("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\nkeep = \"a\"\n",
		4, "keep");
	CFG_BAD("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\nkeep = [1]\n",
		4, "keep");
	/* settings before the bad key are dropped */
	CFG_BAD("hermes_home = \"~/h\"\nhermes_skin = \"s\"\n"
		"hermes_keep = [\"a\"]\nhermes_light_theme = \"L\"\n"
		"hermes_dark_theme = 2\n", 5, "hermes_dark_theme");
	/* set twice */
	CFG_BAD("hermes_skin = \"a\"\nhermes_skin = \"b\"\n", 2, "hermes_skin");
	return (hw_done());
}
