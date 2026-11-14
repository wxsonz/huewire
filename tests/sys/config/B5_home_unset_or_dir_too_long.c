/* B5: a ~ dir with HOME unset, or a resolved dir too long for
** PATH_MAX_LEN: ERR_BAD_INPUT, err names it. sys/config/CONTRACT.md */
#include "config_test.h"

static t_err	load(const char *what, t_config *c)
{
	t_text	err;
	t_err	r;

	err = ct_reset(c);
	r = config_load(c, &err);
	fprintf(stderr, "%s: returned %d, err '%.200s'\n", what, (int)r,
		g_err_buf);
	return (r);
}

static void	home_unset(void)
{
	t_config	c;
	char		saved[PATH_MAX_LEN];

	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	unsetenv("HOME");
	/* a ~/ account */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\","
		" \"~/work\" = \"green\" }\n");
	HW_CHECK(load("HOME unset, ~/work", &c) == ERR_BAD_INPUT,
		"HOME unset and a ~/ dir: ERR_BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~/work"), "err names ~/work");
	/* a lone ~ */
	ct_write_config_str("claude_accounts = { \"~\" = \"red\" }\n");
	HW_CHECK(load("HOME unset, ~", &c) == ERR_BAD_INPUT,
		"HOME unset and a lone ~: ERR_BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~"), "err names ~");
	/* no file: the default ~/.claude needs HOME too */
	{
		char	path[PATH_MAX_LEN];

		ct_config_path(path, sizeof(path));
		unlink(path);
	}
	HW_CHECK(load("HOME unset, no file", &c) == ERR_BAD_INPUT,
		"HOME unset and the default ~/.claude: ERR_BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~/.claude"), "err names ~/.claude");
	/* not every dir needs HOME: no ~, no error */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\","
		" \"~other\" = \"blue\" }\n");
	HW_CHECK(load("HOME unset, no ~ dir", &c) == ERR_OK,
		"HOME unset but no ~ dir: ERR_OK");
	HW_CHECK(c.naccounts == 2 && strcmp(c.account[0].dir, "/tmp") == 0
		&& strcmp(c.account[1].dir, "~other") == 0,
		"dirs without a leading ~/ stay as written");
	setenv("HOME", saved, 1);
}

/* HOME is a long path (not made: only its length counts); the account
** "~/<pad>" resolves to a dir of exactly `len` characters */
static void	resolved_len(size_t len, bool fits)
{
	static char	home[PATH_MAX_LEN];
	static char	key[PATH_MAX_LEN];
	static char	want[PATH_MAX_LEN + 8];
	static char	text[PATH_MAX_LEN + 64];
	const char	*marker = "longdir_marker";
	size_t		hlen;
	size_t		klen;
	t_config	c;
	t_err		r;

	hlen = 3900;
	memset(home, 'h', hlen);
	home[0] = '/';
	home[hlen] = '\0';
	setenv("HOME", home, 1);
	/* "$HOME/" + pad + marker == len */
	klen = len - hlen - 1;
	memset(key, 'k', klen - strlen(marker));
	memcpy(key + klen - strlen(marker), marker, strlen(marker) + 1);
	snprintf(text, sizeof(text), "claude_accounts = { \"~/%s\" = \"red\" }\n",
		key);
	snprintf(want, sizeof(want), "%s/%s", home, key);
	ct_write_config_str(text);
	r = load(fits ? "resolved dir fits" : "resolved dir too long", &c);
	if (fits)
	{
		HW_CHECK(r == ERR_OK, "a resolved dir of PATH_MAX_LEN - 1: ERR_OK");
		HW_CHECK(r != ERR_OK || (c.naccounts == 1
				&& strcmp(c.account[0].dir, want) == 0),
			"the longest dir that fits is kept whole");
	}
	else
	{
		HW_CHECK(r == ERR_BAD_INPUT,
			"a resolved dir of PATH_MAX_LEN: ERR_BAD_INPUT");
		HW_CHECK(ct_has(g_err_buf, marker), "err names the dir");
	}
}

int	main(void)
{
	char	saved[PATH_MAX_LEN];

	hw_session_begin();
	home_unset();
	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	resolved_len(PATH_MAX_LEN - 1, true);
	resolved_len(PATH_MAX_LEN, false);
	resolved_len(PATH_MAX_LEN + 50, false);
	setenv("HOME", saved, 1);
	return (hw_done());
}
