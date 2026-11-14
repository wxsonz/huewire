/* B2: a known name inside a (non-claude_accounts) inline table, or in its
** array, is ignored; claude_accounts = {} is no account; more than
** ACCOUNTS_MAX accounts is ERR_BAD_INPUT. core/config/CONTRACT.md */
#include "config_test.h"

static const char	*g_names[ACCENT_COUNT] = {
	"red", "green", "yellow", "blue", "magenta", "cyan"
};

/* "claude_accounts = { "~/a0" = "red", ... }" with n accounts */
static void	accounts_text(char *buf, size_t cap, int n)
{
	char	one[48];
	int		i;

	snprintf(buf, cap, "claude_accounts = {");
	for (i = 0; i < n; i++)
	{
		snprintf(one, sizeof(one), "%s \"~/a%d\" = \"%s\"", i ? "," : "",
			i, g_names[i % ACCENT_COUNT]);
		strncat(buf, one, cap - strlen(buf) - 1);
	}
	strncat(buf, " }\n", cap - strlen(buf) - 1);
}

int	main(void)
{
	t_config	c;
	char		buf[2048];

	hw_session_begin();
	/* 1. known names inside an inline table, or its array */
	HW_CHECK(cfg_ok("t = { accent = [\"red\"] }\n", &c, "inline array")
		&& cfg_is_defaults(&c),
		"accent as an array inside an inline table is ignored");
	HW_CHECK(cfg_ok("t = { kde_side = \"light\" }\n", &c, "inline kde_side")
		&& cfg_is_defaults(&c),
		"kde_side inside an inline table is ignored");
	HW_CHECK(cfg_ok("t = { claude_side = \"light\", accent = \"red\" }\n",
			&c, "inline claude_side") && cfg_is_defaults(&c),
		"claude_side and accent inside an inline table are ignored");
	HW_CHECK(cfg_ok("t = { claude_accounts = { \"~/x\" = \"red\" } }\n",
			&c, "nested claude_accounts") && cfg_is_defaults(&c),
		"claude_accounts nested in an inline table is ignored");
	HW_CHECK(cfg_ok("t = { k = [\"pink\", \"x\"] }\naccent = \"green\"\n", &c,
			"array inside inline table, then accent")
		&& c.accent == ACCENT_GREEN && c.naccounts == 1
		&& c.account[0].colour == ACCENT_GREEN,
		"an inline table's array does not swallow the next key");
	HW_CHECK(cfg_ok("claude_accounts = { \"~/a\" = \"red\" }\n"
			"t = { \"~/b\" = \"green\" }\n", &c, "accounts then table")
		&& c.naccounts == 1 && strcmp(c.account[0].dir, "~/a") == 0,
		"another inline table's entries are not accounts");
	/* 2. {} is no account, and the accent does not bring one back */
	if (cfg_ok("claude_accounts = {}\naccent = \"red\"\n", &c, "{}"))
	{
		HW_CHECK(c.naccounts == 0, "claude_accounts = {} is 0 accounts");
		HW_CHECK(c.accent == ACCENT_RED, "accent still set");
	}
	else
		g_hw_failed++;
	HW_CHECK(cfg_ok("claude_accounts = { }\n", &c, "{ }")
		&& c.naccounts == 0, "claude_accounts = { } is 0 accounts");
	/* 3. ACCOUNTS_MAX + 1 accounts: refused, naming the key */
	accounts_text(buf, sizeof(buf), ACCOUNTS_MAX + 1);
	CFG_BAD(buf, 1, "claude_accounts");
	accounts_text(buf, sizeof(buf), ACCOUNTS_MAX);
	HW_CHECK(cfg_ok(buf, &c, "ACCOUNTS_MAX") && c.naccounts == ACCOUNTS_MAX,
		"ACCOUNTS_MAX accounts still fit");
	return (hw_done());
}
