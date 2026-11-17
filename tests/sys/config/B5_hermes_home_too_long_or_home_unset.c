/* B5: a hermes home that needs HOME with HOME unset, or resolves (or is
** given) too long for PATH_MAX_LEN: ERR_BAD_INPUT, err names it.
** sys/config/CONTRACT.md */
#include "hermes_test.h"

#define MARK "hermes_long_marker"

/* HOME is 3900 long (not made); "~/<pad>MARK" resolves to len characters */
static void	long_home_key(size_t len, char *home, char *key, char *want)
{
	size_t	hlen;
	size_t	klen;

	hlen = 3900;
	memset(home, 'h', hlen);
	home[0] = '/';
	home[hlen] = '\0';
	klen = len - hlen - 1;
	memset(key, 'k', klen - strlen(MARK));
	memcpy(key + klen - strlen(MARK), MARK, strlen(MARK) + 1);
	snprintf(want, 2 * PATH_MAX_LEN, "%s/%s", home, key);
}

/* the longest home that fits is kept whole; one more is refused */
static void	skin0_resolved_len(void)
{
	static char	home[PATH_MAX_LEN];
	static char	key[PATH_MAX_LEN];
	static char	want[2 * PATH_MAX_LEN];
	static char	text[2 * PATH_MAX_LEN];
	t_config	c;
	t_err		r;
	char		saved[PATH_MAX_LEN];

	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	long_home_key(PATH_MAX_LEN - 1, home, key, want);
	setenv("HOME", home, 1);
	snprintf(text, sizeof(text), "hermes_home = \"~/%s\"\n"
		"hermes_skin = \"a\"\n", key);
	ct_write_config_str(text);
	r = hm_load("skin[0] fits", &c);
	HW_CHECK(r == ERR_OK, "skin[0] home of PATH_MAX_LEN - 1: ERR_OK");
	if (r == ERR_OK)
	{
		hm_check_count(&c, 1, "skin[0] fits");
		hm_check_skin(&c, 0, want, "a", "skin[0] fits");
	}
	long_home_key(PATH_MAX_LEN, home, key, want);
	snprintf(text, sizeof(text), "hermes_home = \"~/%s\"\n"
		"hermes_skin = \"a\"\n", key);
	ct_write_config_str(text);
	r = hm_load("skin[0] too long", &c);
	HW_CHECK(r == ERR_BAD_INPUT, "skin[0] home of PATH_MAX_LEN: BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, MARK), "err names skin[0]'s home");
	setenv("HOME", saved, 1);
}

/* an extra skin's home too long once ~ is resolved */
static void	extra_resolved_too_long(void)
{
	static char	home[PATH_MAX_LEN];
	static char	key[PATH_MAX_LEN];
	static char	want[2 * PATH_MAX_LEN];
	static char	text[2 * PATH_MAX_LEN];
	t_config	c;
	char		saved[PATH_MAX_LEN];

	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	long_home_key(PATH_MAX_LEN, home, key, want);
	setenv("HOME", home, 1);
	snprintf(text, sizeof(text), "hermes_skin = \"a\"\n"
		"hermes_home = \"/opt/ok\"\n[[hermes_skins]]\nhome = \"~/%s\"\n"
		"skin = \"b\"\n", key);
	ct_write_config_str(text);
	HW_CHECK(hm_load("extra too long", &c) == ERR_BAD_INPUT,
		"an extra skin's home too long: BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, MARK), "err names the extra skin's home");
	setenv("HOME", saved, 1);
}

/* $HERMES_HOME itself is PATH_MAX_LEN long */
static void	env_too_long(void)
{
	static char	env[PATH_MAX_LEN + 8];
	static char	text[64];
	t_config	c;
	t_err		r;

	memset(env, 'e', PATH_MAX_LEN);
	env[0] = '/';
	memcpy(env + 100, MARK, strlen(MARK));
	env[PATH_MAX_LEN] = '\0';
	setenv("HERMES_HOME", env, 1);
	snprintf(text, sizeof(text), "hermes_skin = \"a\"\n");
	ct_write_config_str(text);
	r = hm_load("HERMES_HOME too long", &c);
	HW_CHECK(r == ERR_BAD_INPUT, "a HERMES_HOME of PATH_MAX_LEN: BAD_INPUT");
	/* a fitting one: PATH_MAX_LEN - 1 */
	env[PATH_MAX_LEN - 1] = '\0';
	setenv("HERMES_HOME", env, 1);
	r = hm_load("HERMES_HOME fits", &c);
	HW_CHECK(r == ERR_OK, "a HERMES_HOME of PATH_MAX_LEN - 1: ERR_OK");
	if (r == ERR_OK)
		hm_check_skin(&c, 0, env, "a", "HERMES_HOME fits");
	unsetenv("HERMES_HOME");
}

/* HOME unset: every ~ home the user wrote is refused, err names it;
** skin[0]'s default ~/.hermes is dropped instead */
static void	home_unset(void)
{
	t_config	c;
	char		saved[PATH_MAX_LEN];

	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	unsetenv("HERMES_HOME");
	unsetenv("HOME");
	/* an extra skin with ~ */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_home = \"/opt/h\"\nhermes_skin = \"a\"\n"
		"[[hermes_skins]]\nhome = \"~/x\"\nskin = \"b\"\n");
	HW_CHECK(hm_load("extra ~, no HOME", &c) == ERR_BAD_INPUT,
		"HOME unset and an extra skin's ~/: BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~/x"), "err names ~/x");
	/* skin[0] with a ~ home */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_home = \"~\"\nhermes_skin = \"a\"\n");
	HW_CHECK(hm_load("skin[0] ~, no HOME", &c) == ERR_BAD_INPUT,
		"HOME unset and skin[0]'s lone ~: BAD_INPUT");
	/* skin[0] with no home: the default ~/.hermes needs HOME, so skin[0]
	** is dropped (not an error) and the others move down in order */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_skin = \"a\"\n"
		"[[hermes_skins]]\nhome = \"/opt/one\"\nskin = \"s1\"\n"
		"[[hermes_skins]]\nhome = \"/opt/two\"\nskin = \"s2\"\n");
	HW_CHECK(hm_load("default home, no HOME", &c) == ERR_OK,
		"HOME unset and the default ~/.hermes: ERR_OK");
	hm_check_count(&c, 2, "default home, no HOME");
	hm_check_skin(&c, 0, "/opt/one", "s1", "default home, no HOME");
	hm_check_skin(&c, 1, "/opt/two", "s2", "default home, no HOME");
	/* the same with no other skin: none left */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_skin = \"a\"\n");
	HW_CHECK(hm_load("default home alone, no HOME", &c) == ERR_OK,
		"HOME unset, the default ~/.hermes and no other skin: ERR_OK");
	hm_check_count(&c, 0, "default home alone, no HOME");
	/* $HERMES_HOME and an absolute home don't need HOME (accounts do:
	** the default ~/.claude, so the account is given absolute) */
	setenv("HERMES_HOME", "/opt/envh", 1);
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_skin = \"a\"\n");
	HW_CHECK(hm_load("HERMES_HOME, no HOME", &c) == ERR_OK,
		"HOME unset but HERMES_HOME set: ERR_OK");
	hm_check_skin(&c, 0, "/opt/envh", "a", "HERMES_HOME, no HOME");
	unsetenv("HERMES_HOME");
	setenv("HOME", saved, 1);
}

int	main(void)
{
	hw_session_begin();
	skin0_resolved_len();
	extra_resolved_too_long();
	env_too_long();
	home_unset();
	return (hw_done());
}
