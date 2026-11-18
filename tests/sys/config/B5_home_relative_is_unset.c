/* B5: a relative (or empty) HOME is treated as unset, as sys/paths does:
** a ~ dir is refused, skin[0]'s default ~/.hermes is dropped.
** sys/config/CONTRACT.md */
#include "hermes_test.h"

static const char	*g_home[] = {"rel/home", "./h", "~", ""};

static void	one(const char *home)
{
	t_config	c;
	char		what[64];
	char		path[PATH_MAX_LEN];

	snprintf(what, sizeof(what), "HOME=[%s]", home);
	setenv("HOME", home, 1);
	unsetenv("HERMES_HOME");
	/* a ~/ account and a lone ~ are refused, err names them */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\","
		" \"~/work\" = \"green\" }\n");
	HW_CHECK(hm_load(what, &c) == ERR_BAD_INPUT,
		"relative HOME and a ~/ account: ERR_BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~/work"), "err names ~/work");
	ct_write_config_str("claude_accounts = { \"~\" = \"red\" }\n");
	HW_CHECK(hm_load(what, &c) == ERR_BAD_INPUT,
		"relative HOME and a lone ~ account: ERR_BAD_INPUT");
	/* no file: the default ~/.claude needs HOME */
	ct_config_path(path, sizeof(path));
	unlink(path);
	HW_CHECK(hm_load(what, &c) == ERR_BAD_INPUT,
		"relative HOME and the default ~/.claude: ERR_BAD_INPUT");
	HW_CHECK(ct_has(g_err_buf, "~/.claude"), "err names ~/.claude");
	/* skin[0]'s default ~/.hermes: dropped, not an error; an absolute
	** home the user wrote stays */
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_skin = \"a\"\n"
		"[[hermes_skins]]\nhome = \"/opt/one\"\nskin = \"s1\"\n");
	HW_CHECK(hm_load(what, &c) == ERR_OK,
		"relative HOME and the default ~/.hermes: ERR_OK");
	hm_check_count(&c, 1, what);
	hm_check_skin(&c, 0, "/opt/one", "s1", what);
	/* an absolute HERMES_HOME needs no HOME */
	setenv("HERMES_HOME", "/opt/envh", 1);
	ct_write_config_str("claude_accounts = { \"/tmp\" = \"red\" }\n"
		"hermes_skin = \"a\"\n");
	HW_CHECK(hm_load(what, &c) == ERR_OK, "HERMES_HOME and relative HOME");
	hm_check_skin(&c, 0, "/opt/envh", "a", what);
	unsetenv("HERMES_HOME");
}

int	main(void)
{
	char	saved[PATH_MAX_LEN];
	size_t	i;

	hw_session_begin();
	snprintf(saved, sizeof(saved), "%s", ct_env("HOME"));
	for (i = 0; i < sizeof(g_home) / sizeof(*g_home); i++)
		one(g_home[i]);
	setenv("HOME", saved, 1);
	return (hw_done());
}
