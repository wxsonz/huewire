/* B6: hermes_home / hermes_skin set in config.toml win over $HERMES_HOME
** and config.yaml; each is used only when its own key is unset.
** sys/config/CONTRACT.md */
#include "hermes_test.h"

/* both keys set: neither HERMES_HOME nor config.yaml is looked at */
static void	both_set(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];
	char		mine[PATH_MAX_LEN];
	char		text[PATH_MAX_LEN + 128];

	ct_home(env, sizeof(env), "envhome");
	ct_home(mine, sizeof(mine), "mine");
	hm_yaml("envhome", "skin: from_env_yaml\n");
	hm_yaml("mine", "skin: from_my_yaml\n");
	setenv("HERMES_HOME", env, 1);
	snprintf(text, sizeof(text), "hermes_home = \"%s\"\n"
		"hermes_skin = \"chosen\"\n", mine);
	ct_write_config_str(text);
	HW_CHECK(hm_load("both set", &c) == ERR_OK, "both set: ERR_OK");
	hm_check_count(&c, 1, "both set");
	hm_check_skin(&c, 0, mine, "chosen", "both set");
}

/* only hermes_skin: the home is still $HERMES_HOME */
static void	skin_only(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];

	ct_home(env, sizeof(env), "envhome");
	setenv("HERMES_HOME", env, 1);
	ct_write_config_str("hermes_skin = \"chosen\"\n");
	HW_CHECK(hm_load("hermes_skin only", &c) == ERR_OK,
		"hermes_skin only: ERR_OK");
	hm_check_count(&c, 1, "hermes_skin only");
	hm_check_skin(&c, 0, env, "chosen", "hermes_skin only");
}

/* only hermes_skin, no HERMES_HOME: the home is ~/.hermes */
static void	skin_only_no_env(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	unsetenv("HERMES_HOME");
	ct_write_config_str("hermes_skin = \"chosen\"\n");
	HW_CHECK(hm_load("skin only, no env", &c) == ERR_OK,
		"hermes_skin only, no env: ERR_OK");
	ct_home(want, sizeof(want), ".hermes");
	hm_check_count(&c, 1, "skin only, no env");
	hm_check_skin(&c, 0, want, "chosen", "skin only, no env");
}

/* only hermes_home: the name comes from config.yaml in that home, not in
** $HERMES_HOME's */
static void	home_only(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];
	char		mine[PATH_MAX_LEN];
	char		text[PATH_MAX_LEN + 128];

	hm_yaml("envhome", "skin: from_env_yaml\n");
	hm_yaml("mine", "skin: from_my_yaml\n");
	ct_home(env, sizeof(env), "envhome");
	ct_home(mine, sizeof(mine), "mine");
	setenv("HERMES_HOME", env, 1);
	snprintf(text, sizeof(text), "hermes_home = \"%s\"\n", mine);
	ct_write_config_str(text);
	HW_CHECK(hm_load("hermes_home only", &c) == ERR_OK,
		"hermes_home only: ERR_OK");
	hm_check_count(&c, 1, "hermes_home only");
	hm_check_skin(&c, 0, mine, "from_my_yaml", "hermes_home only");
}

static void	home_only_no_yaml(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];
	char		other[PATH_MAX_LEN];
	char		text[PATH_MAX_LEN + 128];

	ct_home(env, sizeof(env), "envhome");
	ct_home(other, sizeof(other), "bare");
	hm_mkdir("bare");
	setenv("HERMES_HOME", env, 1);
	snprintf(text, sizeof(text), "hermes_home = \"%s\"\n", other);
	ct_write_config_str(text);
	HW_CHECK(hm_load("hermes_home, no yaml", &c) == ERR_OK,
		"hermes_home without a config.yaml: ERR_OK");
	hm_check_count(&c, 0, "hermes_home, no yaml");
}

/* a "~" in hermes_home still wins, and a "~" yaml name is found there */
static void	tilde_home_only(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	hm_yaml("mine", "skin: from_my_yaml\n");
	setenv("HERMES_HOME", "/nonexistent/hermes", 1);
	ct_write_config_str("hermes_home = \"~/mine\"\n");
	HW_CHECK(hm_load("~ hermes_home", &c) == ERR_OK,
		"hermes_home ~/mine: ERR_OK");
	ct_home(want, sizeof(want), "mine");
	hm_check_count(&c, 1, "~ hermes_home");
	hm_check_skin(&c, 0, want, "from_my_yaml", "~ hermes_home");
}

int	main(void)
{
	hw_session_begin();
	both_set();
	skin_only();
	skin_only_no_env();
	home_only();
	home_only_no_yaml();
	tilde_home_only();
	return (hw_done());
}
