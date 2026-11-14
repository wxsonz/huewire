/* B2: accent, kde_side, claude_side and claude_accounts at the top level
** set the config; an account's colour follows accent until
** claude_accounts is set. core/config/CONTRACT.md */
#include "config_test.h"

static const char	*g_names[ACCENT_COUNT] = {
	"red", "green", "yellow", "blue", "magenta", "cyan"
};

int	main(void)
{
	t_config	c;
	char		buf[2048];
	char		dir[32];
	int			i;

	hw_session_begin();
	config_defaults(&c);
	HW_CHECK(cfg_is_defaults(&c), "config_defaults is gcs's defaults");
	HW_CHECK(c.account[0].exists == false, "core does not look for the dir");
	for (i = 0; i < ACCENT_COUNT; i++)
	{
		snprintf(buf, sizeof(buf), "accent = \"%s\"\n", g_names[i]);
		if (!cfg_ok(buf, &c, buf))
			g_hw_failed++;
		else
		{
			HW_CHECK(c.accent == (t_accent)i, "accent name");
			HW_CHECK(c.naccounts == 1
				&& strcmp(c.account[0].dir, "~/.claude") == 0
				&& c.account[0].colour == (t_accent)i,
				"the default account wears the accent");
			HW_CHECK(c.kde_side == SIDE_DARK && c.claude_side == SIDE_DARK,
				"sides stay dark");
		}
	}
	HW_CHECK(cfg_ok("kde_side = \"light\"\n", &c, "kde light")
		&& c.kde_side == SIDE_LIGHT && c.claude_side == SIDE_DARK
		&& c.accent == ACCENT_BLUE, "kde_side light");
	HW_CHECK(cfg_ok("kde_side = \"dark\"\n", &c, "kde dark")
		&& c.kde_side == SIDE_DARK, "kde_side dark");
	HW_CHECK(cfg_ok("claude_side = \"light\"\n", &c, "claude light")
		&& c.claude_side == SIDE_LIGHT && c.kde_side == SIDE_DARK,
		"claude_side light");
	HW_CHECK(cfg_ok("claude_side = \"dark\"\n", &c, "claude dark")
		&& c.claude_side == SIDE_DARK, "claude_side dark");
	/* accounts: in order, dirs as written, their own colours */
	if (cfg_ok("accent = \"red\"\nclaude_accounts = { \"~/.claude\" = "
			"\"green\", \"~/.claude-b\" = \"cyan\", \"/abs/dir\" = "
			"\"red\" }\n", &c, "three accounts"))
	{
		HW_CHECK(c.accent == ACCENT_RED, "accent stays");
		HW_CHECK(c.naccounts == 3, "three accounts");
		HW_CHECK(strcmp(c.account[0].dir, "~/.claude") == 0
			&& c.account[0].colour == ACCENT_GREEN, "account 1");
		HW_CHECK(strcmp(c.account[1].dir, "~/.claude-b") == 0
			&& c.account[1].colour == ACCENT_CYAN, "account 2");
		HW_CHECK(strcmp(c.account[2].dir, "/abs/dir") == 0
			&& c.account[2].colour == ACCENT_RED, "account 3");
	}
	else
		g_hw_failed++;
	/* accent after claude_accounts does not recolour them */
	if (cfg_ok("claude_accounts = { \"~/x\" = \"yellow\" }\n"
			"accent = \"magenta\"\n", &c, "accounts then accent"))
		HW_CHECK(c.accent == ACCENT_MAGENTA && c.naccounts == 1
			&& strcmp(c.account[0].dir, "~/x") == 0
			&& c.account[0].colour == ACCENT_YELLOW,
			"accounts keep their colours whatever comes after");
	else
		g_hw_failed++;
	/* ACCOUNTS_MAX accounts fit */
	strcpy(buf, "claude_accounts = {");
	for (i = 0; i < ACCOUNTS_MAX; i++)
	{
		snprintf(dir, sizeof(dir), "%s \"~/a%d\" = \"%s\"", i ? "," : "",
			i, g_names[i % ACCENT_COUNT]);
		strcat(buf, dir);
	}
	strcat(buf, " }\n");
	if (cfg_ok(buf, &c, "ACCOUNTS_MAX accounts"))
	{
		HW_CHECK(c.naccounts == ACCOUNTS_MAX, "ACCOUNTS_MAX accounts");
		for (i = 0; i < ACCOUNTS_MAX && (uint32_t)i < c.naccounts; i++)
		{
			snprintf(dir, sizeof(dir), "~/a%d", i);
			HW_CHECK(strcmp(c.account[i].dir, dir) == 0
				&& c.account[i].colour == (t_accent)(i % ACCENT_COUNT),
				"each account in order");
		}
	}
	else
		g_hw_failed++;
	return (hw_done());
}
