/* B6: each [[hermes_skins]] element is the next skin (skin[1] on): its
** home, skin and keep, in order; an element starts at the table's first
** key and at a key the current one already has. core/config/CONTRACT.md */
#include "hermes_test.h"

static const char *const	g_none[] = {NULL};
static const char *const	g_ab[] = {"a", "b", NULL};
static const char *const	g_three[] = {"banner", "status", "prompt", NULL};

int	main(void)
{
	t_config	c;

	hw_session_begin();
	if (cfg_ok("[[hermes_skins]]\nhome = \"~/one\"\nskin = \"first\"\n"
			"keep = [\"a\", \"b\"]\n", &c, "one element"))
	{
		HW_CHECK(c.nskins == 2, "skin[0] and one element");
		HW_CHECK(cfg_skin_is(&c, 0, "", "", g_none),
			"skin[0] stays the default");
		HW_CHECK(cfg_skin_is(&c, 1, "~/one", "first", g_ab),
			"skin[1]: home, skin, keep as written");
		HW_CHECK(cfg_is_defaults(&c), "the rest stays the defaults");
	}
	else
		g_hw_failed++;
	/* keys in either order, keep optional, keep over several lines */
	if (cfg_ok("hermes_skin = \"main\"\n"
			"[[hermes_skins]]\nskin = \"s1\"\nhome = '~/h1'\n"
			"[[hermes_skins]]\nkeep = [\n  \"banner\",\n  \"status\",\n"
			"  \"prompt\",\n]\nhome = \"/abs/h2\"\nskin = 's2'\n"
			"[[hermes_skins]]\nhome = \"~/h3\"\nkeep = []\nskin = \"s3\"\n",
			&c, "three elements"))
	{
		HW_CHECK(c.nskins == 4, "skin[0] and three elements");
		HW_CHECK(cfg_skin_is(&c, 0, "", "main", g_none),
			"skin[0] from hermes_skin");
		HW_CHECK(cfg_skin_is(&c, 1, "~/h1", "s1", g_none),
			"skin[1]: skin before home, no keep");
		HW_CHECK(cfg_skin_is(&c, 2, "/abs/h2", "s2", g_three),
			"skin[2]: keep first, over several lines");
		HW_CHECK(cfg_skin_is(&c, 3, "~/h3", "s3", g_none),
			"skin[3]: keep = [] between home and skin");
	}
	else
		g_hw_failed++;
	/* the same skin twice is two elements */
	HW_CHECK(cfg_ok("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\n"
			"[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\n", &c, "twice")
		&& c.nskins == 3 && cfg_skin_is(&c, 1, "~/h", "s", g_none)
		&& cfg_skin_is(&c, 2, "~/h", "s", g_none),
		"two equal elements are two skins");
	/* keys before the first header are top-level; after it, the element's */
	if (cfg_ok("accent = \"green\"\nhermes_home = \"~/top\"\n"
			"[[hermes_skins]]\nhome = \"~/e\"\nskin = \"e\"\n", &c, "mixed"))
	{
		HW_CHECK(c.accent == ACCENT_GREEN, "accent set");
		HW_CHECK(cfg_skin_is(&c, 0, "~/top", "", g_none),
			"skin[0] from the top level");
		HW_CHECK(c.nskins == 2 && cfg_skin_is(&c, 1, "~/e", "e", g_none),
			"skin[1] from the element");
	}
	else
		g_hw_failed++;
	/* unknown keys inside an element are ignored (as gcs) */
	HW_CHECK(cfg_ok("[[hermes_skins]]\nname = \"x\"\nhome = \"~/h\"\n"
			"accent = \"purple\"\nskin = \"s\"\nwidth = 80\n", &c,
			"unknown keys in an element")
		&& c.nskins == 2 && cfg_skin_is(&c, 1, "~/h", "s", g_none)
		&& cfg_is_defaults(&c), "unknown keys in an element are ignored");
	/* a key twice under ONE header is set twice, not a new element */
	CFG_REJECTS("[[hermes_skins]]\nhome = \"~/a\"\nskin = \"a\"\n"
		"home = \"~/b\"\nskin = \"b\"\n", "home twice under one header");
	/* no home or no skin */
	CFG_REJECTS("[[hermes_skins]]\nskin = \"s\"\n", "no home");
	CFG_REJECTS("[[hermes_skins]]\nhome = \"~/h\"\n", "no skin");
	CFG_REJECTS("[[hermes_skins]]\nkeep = [\"a\"]\n", "keep only");
	CFG_REJECTS("[[hermes_skins]]\nhome = \"~/h\"\nkeep = [\"a\"]\n"
		"[[hermes_skins]]\nhome = \"~/h2\"\nskin = \"s2\"\n",
		"first element has no skin");
	CFG_REJECTS("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\n"
		"[[hermes_skins]]\nskin = \"s2\"\nkeep = []\n",
		"last element has no home");
	return (hw_done());
}
