/* B2: a single-bracket [hermes_skins] table is another table header, so
** everything under it is ignored; only [[hermes_skins]] makes a skin (B6).
** core/config/CONTRACT.md */
#include "hermes_test.h"

static const char *const	g_none[] = {NULL};

int	main(void)
{
	t_config	c;

	hw_session_begin();
	HW_CHECK(cfg_ok("[hermes_skins]\nhome = \"~/x\"\nskin = \"y\"\n"
			"keep = [\"a\"]\n", &c, "table with home and skin")
		&& cfg_hermes_is_defaults(&c) && cfg_is_defaults(&c),
		"[hermes_skins] adds no skin");
	HW_CHECK(cfg_ok("[hermes_skins]\nhome = \"~/x\"\n", &c, "no skin")
		&& cfg_hermes_is_defaults(&c),
		"[hermes_skins] without a skin is not an error");
	HW_CHECK(cfg_ok("  [hermes_skins]\n\thome = \"~/x\"\n", &c, "indented")
		&& cfg_hermes_is_defaults(&c), "an indented [hermes_skins]");
	HW_CHECK(cfg_ok("[hermes_skins]\nhome = 7\nskin = []\n", &c,
			"wrong types") && cfg_hermes_is_defaults(&c),
		"wrong types under [hermes_skins] are ignored");
	/* an element, then the table: the element is complete and the
	** table's keys do not change it */
	HW_CHECK(cfg_ok("[[hermes_skins]]\nhome = \"~/h1\"\nskin = \"s1\"\n"
			"[hermes_skins]\nhome = \"~/x\"\nskin = \"y\"\n", &c,
			"element then table")
		&& c.nskins == 2 && cfg_skin_is(&c, 1, "~/h1", "s1", g_none),
		"[hermes_skins] after an element leaves the element alone");
	/* a table with no skin after an element: no "needs skin" error */
	HW_CHECK(cfg_ok("[[hermes_skins]]\nhome = \"~/h1\"\nskin = \"s1\"\n"
			"[hermes_skins]\nhome = \"~/x\"\n"
			"[[hermes_skins]]\nhome = \"~/h2\"\nskin = \"s2\"\n", &c,
			"element, table, element")
		&& c.nskins == 3 && cfg_skin_is(&c, 1, "~/h1", "s1", g_none)
		&& cfg_skin_is(&c, 2, "~/h2", "s2", g_none),
		"an element after the table is the next skin");
	/* the table, then an element */
	HW_CHECK(cfg_ok("[hermes_skins]\nhome = \"~/x\"\nskin = \"y\"\n"
			"[[hermes_skins]]\nhome = \"~/h1\"\nskin = \"s1\"\n", &c,
			"table then element")
		&& c.nskins == 2 && cfg_skin_is(&c, 1, "~/h1", "s1", g_none),
		"an element after the table is skin[1]");
	/* top-level keys still work around the table */
	HW_CHECK(cfg_ok("hermes_skin = \"main\"\n[hermes_skins]\nskin = \"y\"\n"
			"[other]\nskin = \"z\"\n", &c, "top-level key kept")
		&& c.nskins == 1 && cfg_skin_is(&c, 0, "", "main", g_none),
		"skin[0] from hermes_skin is untouched");
	return (hw_done());
}
