/* B3: a file config_parse refuses: its error and err line; out holds the
** defaults. sys/config/CONTRACT.md */
#include "config_test.h"

static void	refused(const char *what, const char *text, const char *line)
{
	t_config	c;
	t_text		err;
	t_err		r;
	char		home[PATH_MAX_LEN];

	ct_write_config_str(text);
	err = ct_reset(&c);
	r = config_load(&c, &err);
	if (r != ERR_BAD_INPUT || !ct_has(g_err_buf, line))
		fprintf(stderr, "%s: returned %d, err '%s', want ERR_BAD_INPUT and"
			" '%s'\n", what, (int)r, g_err_buf, line);
	HW_CHECK(r == ERR_BAD_INPUT, "a refused file: config_parse's error");
	HW_CHECK(ct_has(g_err_buf, line), "err holds config_parse's line");
	HW_CHECK(!err.full, "the err line fits");
	if (r != ERR_BAD_INPUT)
		return ;
	ct_check_default_settings(&c);
	/* the defaults: ~/.claude, written as is or resolved */
	ct_home(home, sizeof(home), ".claude");
	if (c.naccounts == 1)
		HW_CHECK(strcmp(c.account[0].dir, "~/.claude") == 0
			|| strcmp(c.account[0].dir, home) == 0,
			"the default account is ~/.claude");
}

int	main(void)
{
	hw_session_begin();
	/* a known key with a wrong value, after a good one: nothing kept */
	refused("bad accent", "accent = \"red\"\nkde_side = \"up\"\n",
		"config.toml:2:");
	/* a key set twice */
	refused("key twice", "# c\naccent = \"red\"\naccent = \"green\"\n",
		"config.toml:3:");
	/* bad syntax */
	refused("bad syntax", "claude_accounts = { \"~/a\" = \"red\"\n",
		"config.toml:1:");
	/* more than ACCOUNTS_MAX accounts */
	refused("nine accounts",
		"\n\nclaude_accounts = { \"~/1\" = \"red\", \"~/2\" = \"red\","
		" \"~/3\" = \"red\", \"~/4\" = \"red\", \"~/5\" = \"red\","
		" \"~/6\" = \"red\", \"~/7\" = \"red\", \"~/8\" = \"red\","
		" \"~/9\" = \"red\" }\n", "config.toml:3:");
	/* a NUL byte */
	ct_write_config("accent = \"red\"\n\0\n", 17);
	{
		t_config	c;
		t_text		err;

		err = ct_reset(&c);
		HW_CHECK(config_load(&c, &err) == ERR_BAD_INPUT,
			"a NUL byte is ERR_BAD_INPUT");
		ct_check_default_settings(&c);
	}
	return (hw_done());
}
