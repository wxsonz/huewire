/* B2: hermes_home, hermes_skin, hermes_keep (skin[0], as written) and
** hermes_light_theme, hermes_dark_theme at the top level set the config.
** core/config/CONTRACT.md */
#include "hermes_test.h"

static const char *const	g_none[] = {NULL};
static const char *const	g_two[] = {"banner", "prompt_symbol", NULL};

static char	g_buf[16384];
static char	g_long[4200];

int	main(void)
{
	t_config	c;
	char		key[32];
	int			i;

	hw_session_begin();
	if (cfg_ok("hermes_home = \"~/.hermes\"\nhermes_skin = \"my-skin\"\n"
			"hermes_keep = [\"banner\", \"prompt_symbol\"]\n", &c, "skin[0]"))
	{
		HW_CHECK(c.nskins == 1, "still one skin");
		HW_CHECK(cfg_skin_is(&c, 0, "~/.hermes", "my-skin", g_two),
			"skin[0]: home and skin as written, keep in order");
		HW_CHECK(c.hermes_light_theme[0] == '\0'
			&& c.hermes_dark_theme[0] == '\0', "no hermes themes");
		HW_CHECK(cfg_is_defaults(&c), "the rest stays the defaults");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("hermes_skin = 'only'\n", &c, "skin alone")
		&& c.nskins == 1 && cfg_skin_is(&c, 0, "", "only", g_none),
		"hermes_skin alone: skin[0] has no home");
	HW_CHECK(cfg_ok("hermes_home = '/abs/hermes'\n", &c, "home alone")
		&& c.nskins == 1 && cfg_skin_is(&c, 0, "/abs/hermes", "", g_none),
		"hermes_home alone: skin[0] has no skin (sys/config resolves it)");
	HW_CHECK(cfg_ok("hermes_keep = []\n", &c, "empty keep")
		&& cfg_skin_is(&c, 0, "", "", g_none), "hermes_keep = [] keeps none");
	HW_CHECK(cfg_ok("hermes_keep = [\n  \"banner\",\n  \"prompt_symbol\",\n]\n",
			&c, "keep over lines") && cfg_skin_is(&c, 0, "", "", g_two),
		"hermes_keep over several lines, trailing comma");
	HW_CHECK(cfg_ok("hermes_keep = [\"banner\", \"prompt_symbol\"]\n"
			"hermes_skin = \"x\"\nhermes_home = \"~/h\"\n", &c, "any order")
		&& cfg_skin_is(&c, 0, "~/h", "x", g_two),
		"the three keys in any order");
	if (cfg_ok("hermes_light_theme = \"Kanso Pearl\"\n"
			"hermes_dark_theme = 'Kanso Ink'\n", &c, "themes"))
	{
		HW_CHECK(strcmp(c.hermes_light_theme, "Kanso Pearl") == 0,
			"hermes_light_theme as written");
		HW_CHECK(strcmp(c.hermes_dark_theme, "Kanso Ink") == 0,
			"hermes_dark_theme as written");
		HW_CHECK(c.nskins == 1 && cfg_skin_is(&c, 0, "", "", g_none),
			"themes do not touch the skins");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("hermes_dark_theme = \"Only Dark\"\n", &c, "dark only")
		&& c.hermes_light_theme[0] == '\0'
		&& strcmp(c.hermes_dark_theme, "Only Dark") == 0,
		"one theme set, the other stays empty");
	/* the longest values that fit their fields */
	snprintf(g_buf, sizeof(g_buf), "hermes_home = \"%s\"\n",
		cfg_fill(g_long, 'h', PATH_MAX_LEN - 1));
	HW_CHECK(cfg_ok(g_buf, &c, "longest home")
		&& strlen(c.skin[0].home) == PATH_MAX_LEN - 1,
		"a home of PATH_MAX_LEN - 1 bytes fits");
	snprintf(g_buf, sizeof(g_buf), "hermes_skin = \"%s\"\n"
		"hermes_light_theme = \"%s\"\nhermes_dark_theme = \"%s\"\n",
		cfg_fill(g_long, 's', NAME_MAX_LEN - 1), g_long, g_long);
	HW_CHECK(cfg_ok(g_buf, &c, "longest names")
		&& strlen(c.skin[0].skin) == NAME_MAX_LEN - 1
		&& strlen(c.hermes_light_theme) == NAME_MAX_LEN - 1
		&& strlen(c.hermes_dark_theme) == NAME_MAX_LEN - 1,
		"a skin and themes of NAME_MAX_LEN - 1 bytes fit");
	/* HERMES_KEEP_MAX keeps of HERMES_KEY_LEN - 1 bytes fit */
	strcpy(g_buf, "hermes_keep = [");
	for (i = 0; i < HERMES_KEEP_MAX; i++)
	{
		snprintf(key, sizeof(key), "%s\"%02d", i ? ", " : "", i);
		strcat(g_buf, key);
		strcat(g_buf, cfg_fill(g_long, 'k', HERMES_KEY_LEN - 3));
		strcat(g_buf, "\"");
	}
	strcat(g_buf, "]\n");
	if (cfg_ok(g_buf, &c, "HERMES_KEEP_MAX keeps"))
	{
		HW_CHECK(c.skin[0].nkeep == HERMES_KEEP_MAX, "HERMES_KEEP_MAX keeps");
		for (i = 0; i < HERMES_KEEP_MAX && (uint32_t)i < c.skin[0].nkeep; i++)
		{
			snprintf(key, sizeof(key), "%02d", i);
			HW_CHECK(strncmp(c.skin[0].keep[i], key, 2) == 0
				&& strlen(c.skin[0].keep[i]) == HERMES_KEY_LEN - 1,
				"each keep in order, whole");
		}
	}
	else
		g_hw_failed++;
	return (hw_done());
}
