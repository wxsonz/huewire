/* B2: targets at the top level replaces the default list in order,
** including [] (none) and unchecked names; up to TARGETS_MAX names of
** TARGET_NAME_LEN - 1 bytes fit. core/config/CONTRACT.md */
#include "config_test.h"

static int	targets_are(const t_config *c, uint32_t n,
			const char *const *names)
{
	uint32_t	i;

	if (c->ntargets != n)
		return (0);
	for (i = 0; i < n; i++)
	{
		if (strcmp(c->target[i], names[i]) != 0)
			return (0);
	}
	return (1);
}

static void	test_limits(void)
{
	t_config	c;
	char		buf[1024];
	char		name[TARGET_NAME_LEN];
	int			i;

	memset(name, 't', TARGET_NAME_LEN - 1);
	name[TARGET_NAME_LEN - 1] = '\0';
	strcpy(buf, "targets = [");
	for (i = 0; i < TARGETS_MAX; i++)
	{
		snprintf(name, sizeof(name), "%02d", i);
		memset(name + 2, 't', TARGET_NAME_LEN - 3);
		name[TARGET_NAME_LEN - 1] = '\0';
		if (i > 0)
			strcat(buf, ", ");
		strcat(buf, "\"");
		strcat(buf, name);
		strcat(buf, "\"");
	}
	strcat(buf, "]\n");
	if (cfg_ok(buf, &c, "TARGETS_MAX targets"))
	{
		HW_CHECK(c.ntargets == TARGETS_MAX, "TARGETS_MAX targets fit");
		for (i = 0; i < TARGETS_MAX && (uint32_t)i < c.ntargets; i++)
		{
			snprintf(name, sizeof(name), "%02d", i);
			HW_CHECK(strncmp(c.target[i], name, 2) == 0
				&& strlen(c.target[i]) == TARGET_NAME_LEN - 1,
				"each target in order, TARGET_NAME_LEN - 1 bytes");
		}
	}
	else
		g_hw_failed++;
}

int	main(void)
{
	t_config					c;
	static const char *const	two[] = {"tmux", "mako"};
	static const char *const	one[] = {"yazi"};
	static const char *const	multi[] = {"kde", "spicetify"};
	static const char *const	unchecked[] = {"not-a-target", ""};

	hw_session_begin();
	if (cfg_ok("targets = [\"tmux\", \"mako\"]\n", &c, "two targets"))
	{
		HW_CHECK(targets_are(&c, 2, two), "replaces defaults in order");
		HW_CHECK(c.accent == ACCENT_BLUE && c.naccounts == 1
			&& c.nskins == 1, "the rest stays the defaults");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("targets = []\n", &c, "empty") && c.ntargets == 0,
		"targets = [] leaves no targets");
	HW_CHECK(cfg_ok("targets = []\naccent = \"red\"\n", &c, "empty then key")
		&& c.ntargets == 0 && c.accent == ACCENT_RED,
		"targets = [] then another key");
	HW_CHECK(cfg_ok("\"targets\" = ['yazi']\n", &c, "quoted key")
		&& targets_are(&c, 1, one), "quoted key sets targets");
	HW_CHECK(cfg_ok("targets = [\n  \"kde\", # plasma\n  'spicetify',\n]\n",
			&c, "multiline") && targets_are(&c, 2, multi),
		"multi-line targets with comment and trailing comma");
	HW_CHECK(cfg_ok("targets = [\"not-a-target\", \"\"]\n", &c, "unchecked")
		&& targets_are(&c, 2, unchecked),
		"names are kept as written without checking");
	HW_CHECK(cfg_ok("hermes_keep = [\"banner\"]\ntargets = [\"yazi\"]\n",
			&c, "keep then targets")
		&& c.skin[0].nkeep == 1
		&& strcmp(c.skin[0].keep[0], "banner") == 0
		&& targets_are(&c, 1, one), "hermes_keep before targets");
	HW_CHECK(cfg_ok("targets = [\"yazi\"]\nhermes_keep = [\"banner\"]\n",
			&c, "targets then keep")
		&& targets_are(&c, 1, one) && c.skin[0].nkeep == 1
		&& strcmp(c.skin[0].keep[0], "banner") == 0,
		"targets before hermes_keep");
	HW_CHECK(cfg_ok("[[other_aot]]\ntargets = [\"mako\"]\n", &c, "[[aot]]")
		&& c.ntargets == 4, "under [[aot]] targets is ignored");
	HW_CHECK(cfg_ok("t = { targets = [\"mako\"] }\n", &c, "inline table")
		&& c.ntargets == 4, "inside an inline table targets is ignored");
	HW_CHECK(cfg_ok("[[hermes_skins]]\nhome = \"~/h\"\nskin = \"s\"\n"
			"targets = [\"mako\"]\n", &c, "in hermes_skins")
		&& c.ntargets == 4, "inside [[hermes_skins]] targets is ignored");
	test_limits();
	return (hw_done());
}
