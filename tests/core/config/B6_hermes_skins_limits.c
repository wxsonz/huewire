/* B6: over HERMES_SKINS_MAX skins or HERMES_KEEP_MAX keeps, or a value
** too long for its field, is ERR_BAD_INPUT; the limits themselves fit.
** core/config/CONTRACT.md */
#include "hermes_test.h"

static char	g_buf[32768];
static char	g_long[4200];

/* n [[hermes_skins]] elements, home ~/h<i>, skin s<i> */
static const char	*skins_text(int n)
{
	char	one[96];
	int		i;

	g_buf[0] = '\0';
	for (i = 0; i < n; i++)
	{
		snprintf(one, sizeof(one), "[[hermes_skins]]\nhome = \"~/h%d\"\n"
			"skin = \"s%d\"\n", i, i);
		strcat(g_buf, one);
	}
	return (g_buf);
}

/* a keep array of n keys k<i> */
static const char	*keep_text(const char *prefix, int n)
{
	char	one[32];
	int		i;

	strcpy(g_buf, prefix);
	strcat(g_buf, "keep = [");
	for (i = 0; i < n; i++)
	{
		snprintf(one, sizeof(one), "%s\"k%d\"", i ? ", " : "", i);
		strcat(g_buf, one);
	}
	strcat(g_buf, "]\n");
	return (g_buf);
}

int	main(void)
{
	t_config	c;
	char		home[16];
	char		skin[16];
	int			i;

	hw_session_begin();
	/* skins: skin[0] and HERMES_SKINS_MAX - 1 elements fit */
	if (cfg_ok(skins_text(HERMES_SKINS_MAX - 1), &c, "HERMES_SKINS_MAX"))
	{
		HW_CHECK(c.nskins == HERMES_SKINS_MAX, "HERMES_SKINS_MAX skins");
		for (i = 1; i < HERMES_SKINS_MAX && (uint32_t)i < c.nskins; i++)
		{
			snprintf(home, sizeof(home), "~/h%d", i - 1);
			snprintf(skin, sizeof(skin), "s%d", i - 1);
			HW_CHECK(strcmp(c.skin[i].home, home) == 0
				&& strcmp(c.skin[i].skin, skin) == 0, "each skin in order");
		}
	}
	else
		g_hw_failed++;
	CFG_REJECTS(skins_text(HERMES_SKINS_MAX), "one skin too many");
	CFG_REJECTS(skins_text(HERMES_SKINS_MAX + 3), "several too many");
	/* keeps: HERMES_KEEP_MAX fit, one more does not */
	HW_CHECK(cfg_ok(keep_text("[[hermes_skins]]\nhome = \"~/h\"\n"
				"skin = \"s\"\n", HERMES_KEEP_MAX), &c, "element keeps")
		&& c.nskins == 2 && c.skin[1].nkeep == HERMES_KEEP_MAX
		&& strcmp(c.skin[1].keep[HERMES_KEEP_MAX - 1], "k31") == 0,
		"an element with HERMES_KEEP_MAX keeps");
	CFG_REJECTS(keep_text("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\n",
			HERMES_KEEP_MAX + 1), "element: one keep too many");
	CFG_REJECTS(keep_text("hermes_", HERMES_KEEP_MAX + 1),
		"hermes_keep: one keep too many");
	/* values too long for their fields */
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"%s\"\n"
		"skin = \"s\"\n", cfg_fill(g_long, 'h', PATH_MAX_LEN - 1));
	HW_CHECK(cfg_ok(g_buf, &c, "longest element home")
		&& strlen(c.skin[1].home) == PATH_MAX_LEN - 1,
		"an element home of PATH_MAX_LEN - 1 bytes fits");
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"%s\"\n"
		"skin = \"s\"\n", cfg_fill(g_long, 'h', PATH_MAX_LEN));
	CFG_REJECTS(g_buf, "element home too long");
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"~/h\"\n"
		"skin = \"%s\"\n", cfg_fill(g_long, 's', NAME_MAX_LEN - 1));
	HW_CHECK(cfg_ok(g_buf, &c, "longest element skin")
		&& strlen(c.skin[1].skin) == NAME_MAX_LEN - 1,
		"an element skin of NAME_MAX_LEN - 1 bytes fits");
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"~/h\"\n"
		"skin = \"%s\"\n", cfg_fill(g_long, 's', NAME_MAX_LEN));
	CFG_REJECTS(g_buf, "element skin too long");
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"~/h\"\n"
		"skin = \"s\"\nkeep = [\"%s\"]\n",
		cfg_fill(g_long, 'k', HERMES_KEY_LEN - 1));
	HW_CHECK(cfg_ok(g_buf, &c, "longest element keep")
		&& c.skin[1].nkeep == 1
		&& strlen(c.skin[1].keep[0]) == HERMES_KEY_LEN - 1,
		"a keep of HERMES_KEY_LEN - 1 bytes fits");
	snprintf(g_buf, sizeof(g_buf), "[[hermes_skins]]\nhome = \"~/h\"\n"
		"skin = \"s\"\nkeep = [\"%s\"]\n",
		cfg_fill(g_long, 'k', HERMES_KEY_LEN));
	CFG_REJECTS(g_buf, "element keep too long");
	/* the top-level keys too */
	snprintf(g_buf, sizeof(g_buf), "hermes_home = \"%s\"\n",
		cfg_fill(g_long, 'h', PATH_MAX_LEN));
	CFG_REJECTS(g_buf, "hermes_home too long");
	snprintf(g_buf, sizeof(g_buf), "hermes_skin = \"%s\"\n",
		cfg_fill(g_long, 's', NAME_MAX_LEN));
	CFG_REJECTS(g_buf, "hermes_skin too long");
	snprintf(g_buf, sizeof(g_buf), "hermes_keep = [\"%s\"]\n",
		cfg_fill(g_long, 'k', HERMES_KEY_LEN));
	CFG_REJECTS(g_buf, "hermes_keep key too long");
	snprintf(g_buf, sizeof(g_buf), "hermes_light_theme = \"%s\"\n",
		cfg_fill(g_long, 'l', NAME_MAX_LEN));
	CFG_REJECTS(g_buf, "hermes_light_theme too long");
	snprintf(g_buf, sizeof(g_buf), "hermes_dark_theme = \"%s\"\n",
		cfg_fill(g_long, 'd', NAME_MAX_LEN));
	CFG_REJECTS(g_buf, "hermes_dark_theme too long");
	return (hw_done());
}
