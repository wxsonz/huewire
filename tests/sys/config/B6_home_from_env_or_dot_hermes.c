/* B6: skin[0]'s empty home becomes $HERMES_HOME, else ~/.hermes.
** sys/config/CONTRACT.md */
#include "hermes_test.h"

/* a skin name comes from config.yaml in the home, so skin[0] stays */
static void	no_env_dot_hermes(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	unsetenv("HERMES_HOME");
	hm_yaml(".hermes", "skin: forest\n");
	ct_write_config_str("accent = \"red\"\n");
	HW_CHECK(hm_load("no HERMES_HOME", &c) == ERR_OK,
		"no HERMES_HOME: ERR_OK");
	ct_home(want, sizeof(want), ".hermes");
	hm_check_count(&c, 1, "no HERMES_HOME");
	hm_check_skin(&c, 0, want, "forest", "no HERMES_HOME");
}

static void	hermes_home_set(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	ct_home(want, sizeof(want), "elsewhere/hermes");
	hm_yaml("elsewhere/hermes", "skin: ocean\n");
	hm_yaml(".hermes", "skin: forest\n");
	setenv("HERMES_HOME", want, 1);
	ct_write_config_str("accent = \"red\"\n");
	HW_CHECK(hm_load("HERMES_HOME set", &c) == ERR_OK,
		"HERMES_HOME set: ERR_OK");
	hm_check_count(&c, 1, "HERMES_HOME set");
	hm_check_skin(&c, 0, want, "ocean", "HERMES_HOME set");
	unsetenv("HERMES_HOME");
}

/* no config file at all: the defaults' skin[0] resolves the same way */
static void	no_config_file(void)
{
	t_config	c;
	char		path[PATH_MAX_LEN];
	char		want[PATH_MAX_LEN];

	ct_config_path(path, sizeof(path));
	unlink(path);
	hm_yaml(".hermes", "skin: forest\n");
	HW_CHECK(hm_load("no config.toml", &c) == ERR_OK,
		"no config.toml: ERR_OK");
	ct_home(want, sizeof(want), ".hermes");
	hm_check_count(&c, 1, "no config.toml");
	hm_check_skin(&c, 0, want, "forest", "no config.toml");
	/* the other defaults are still there */
	ct_check_default_settings(&c);
}

/* HERMES_HOME is used for skin[0] only: the extra skins keep their home */
static void	env_not_for_extras(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];
	char		x[PATH_MAX_LEN];
	char		text[2 * PATH_MAX_LEN];

	ct_home(env, sizeof(env), "envhome");
	ct_home(x, sizeof(x), "extra");
	hm_yaml("envhome", "skin: main\n");
	setenv("HERMES_HOME", env, 1);
	snprintf(text, sizeof(text), "[[hermes_skins]]\nhome = \"%s\"\n"
		"skin = \"second\"\n", x);
	ct_write_config_str(text);
	HW_CHECK(hm_load("env, one extra", &c) == ERR_OK,
		"env and an extra skin: ERR_OK");
	hm_check_count(&c, 2, "env, one extra");
	hm_check_skin(&c, 0, env, "main", "env, one extra");
	hm_check_skin(&c, 1, x, "second", "env, one extra");
	unsetenv("HERMES_HOME");
}

int	main(void)
{
	hw_session_begin();
	no_env_dot_hermes();
	hermes_home_set();
	no_config_file();
	env_not_for_extras();
	return (hw_done());
}
