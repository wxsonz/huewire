/* B1: basic strings' escapes (\" \\ \n \t \uXXXX) and literal strings,
** seen through claude_accounts' dirs, kept as written. core/config/CONTRACT.md */
#include "config_test.h"

static void	dir_is(const char *text, const char *want)
{
	t_config	c;

	if (!cfg_ok(text, &c, text))
	{
		g_hw_failed++;
		return ;
	}
	if (c.naccounts != 1 || strcmp(c.account[0].dir, want) != 0)
	{
		fprintf(stderr, "%s: got %u account(s), dir \"%s\", want \"%s\"\n",
			text, c.naccounts, c.naccounts ? c.account[0].dir : "",
			want);
		g_hw_failed++;
	}
}

int	main(void)
{
	t_config	c;

	hw_session_begin();
	dir_is("claude_accounts = { \"~/plain\" = \"red\" }\n", "~/plain");
	dir_is("claude_accounts = { \"~/a\\\"b\" = \"red\" }\n", "~/a\"b");
	dir_is("claude_accounts = { \"~/a\\\\b\" = \"red\" }\n", "~/a\\b");
	dir_is("claude_accounts = { \"~/a\\nb\" = \"red\" }\n", "~/a\nb");
	dir_is("claude_accounts = { \"~/a\\tb\" = \"red\" }\n", "~/a\tb");
	dir_is("claude_accounts = { \"~/caf\\u00e9\" = \"red\" }\n",
		"~/caf\xc3\xa9");
	dir_is("claude_accounts = { \"~/\\u20AC\" = \"red\" }\n",
		"~/\xe2\x82\xac");
	dir_is("claude_accounts = { \"~/\\u0041\" = \"red\" }\n", "~/A");
	dir_is("claude_accounts = { \"~/a#b\" = \"red\" } # c\n", "~/a#b");
	dir_is("claude_accounts = { \"~/a b\" = \"red\" }\n", "~/a b");
	dir_is("claude_accounts = { work = \"red\" }\n", "work");
	/* escapes in values */
	HW_CHECK(cfg_ok("accent = \"\\u0072ed\"\n", &c, "escaped value")
		&& c.accent == ACCENT_RED, "\\u0072ed is red");
	/* a literal string keeps backslashes; the same in a basic string is bad */
	HW_CHECK(cfg_ok("p = 'C:\\q\\path'\n", &c, "literal backslashes"),
		"a literal string takes any backslash");
	CFG_BAD("p = \"C:\\q\"\n", 1, NULL);
	CFG_BAD("p = \"\\u12\"\n", 1, NULL);
	CFG_BAD("p = \"\\uZZZZ\"\n", 1, NULL);
	return (hw_done());
}
