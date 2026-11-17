/* B6: no skin name anywhere (hermes_skin unset, no config.yaml name):
** skin[0] is dropped and the [[hermes_skins]] ones move down in order.
** sys/config/CONTRACT.md */
#include "hermes_test.h"

#define EXTRAS "[[hermes_skins]]\nhome = \"/opt/one\"\nskin = \"s1\"\n" \
	"keep = [\"k1\", \"k2\"]\n" \
	"[[hermes_skins]]\nhome = \"/opt/two\"\nskin = \"s2\"\n" \
	"[[hermes_skins]]\nhome = \"/opt/three\"\nskin = \"s3\"\n"

static void	check_moved_down(const t_config *c, const char *what)
{
	hm_check_count(c, 3, what);
	hm_check_skin(c, 0, "/opt/one", "s1", what);
	hm_check_skin(c, 1, "/opt/two", "s2", what);
	hm_check_skin(c, 2, "/opt/three", "s3", what);
	/* each skin keeps its own keep list */
	if (c->nskins >= 1)
	{
		HW_CHECK(c->skin[0].nkeep == 2, "the first extra keeps two keys");
		if (c->skin[0].nkeep == 2)
			HW_CHECK(strcmp(c->skin[0].keep[0], "k1") == 0
				&& strcmp(c->skin[0].keep[1], "k2") == 0,
				"the first extra's keep list moved with it");
	}
	if (c->nskins >= 2)
		HW_CHECK(c->skin[1].nkeep == 0, "the second extra keeps nothing");
}

/* no config.yaml in ~/.hermes, no hermes_skin */
static void	no_file(void)
{
	t_config	c;

	unsetenv("HERMES_HOME");
	ct_write_config_str(EXTRAS);
	HW_CHECK(hm_load("no config.yaml", &c) == ERR_OK, "no file: ERR_OK");
	check_moved_down(&c, "no config.yaml");
}

/* config.yaml is a folder: no name */
static void	yaml_is_folder(void)
{
	t_config	c;

	hm_yaml_as_folder(".hermes");
	ct_write_config_str(EXTRAS);
	HW_CHECK(hm_load("config.yaml is a folder", &c) == ERR_OK,
		"config.yaml a folder: ERR_OK");
	check_moved_down(&c, "config.yaml is a folder");
}

/* a file with no skin: line, or an empty one */
static void	yaml_without_name(void)
{
	t_config	c;
	char		p[PATH_MAX_LEN];

	ct_home(p, sizeof(p), ".hermes/config.yaml");
	rmdir(p);
	hm_yaml(".hermes", "model: x\ndisplay_skin: y\nskin: \"quoted\"\n");
	ct_write_config_str(EXTRAS);
	HW_CHECK(hm_load("no skin line", &c) == ERR_OK, "no skin line: ERR_OK");
	check_moved_down(&c, "no skin line");
	hm_yaml(".hermes", "");
	HW_CHECK(hm_load("empty config.yaml", &c) == ERR_OK,
		"empty config.yaml: ERR_OK");
	check_moved_down(&c, "empty config.yaml");
}

/* the home is HERMES_HOME and there is no file there either */
static void	env_home_without_file(void)
{
	t_config	c;
	char		env[PATH_MAX_LEN];

	hm_mkdir("envhome");
	ct_home(env, sizeof(env), "envhome");
	setenv("HERMES_HOME", env, 1);
	/* ~/.hermes/config.yaml has no name either, but isn't looked at */
	hm_yaml(".hermes", "skin: not_this\n");
	ct_write_config_str(EXTRAS);
	HW_CHECK(hm_load("HERMES_HOME, no file", &c) == ERR_OK,
		"HERMES_HOME without config.yaml: ERR_OK");
	check_moved_down(&c, "HERMES_HOME, no file");
	unsetenv("HERMES_HOME");
}

/* no skin at all anywhere: no skins, not an error */
static void	nothing_left(void)
{
	t_config	c;

	hm_yaml(".hermes", "model: x\n");
	ct_write_config_str("accent = \"green\"\n");
	HW_CHECK(hm_load("nothing", &c) == ERR_OK, "no skin at all: ERR_OK");
	hm_check_count(&c, 0, "no skin at all");
	HW_CHECK(c.accent == ACCENT_GREEN, "the other keys are kept");
	HW_CHECK(c.naccounts == 1, "the account is still there");
}

/* skin[0] stays when it has a name: nothing moves */
static void	named_stays(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	hm_yaml(".hermes", "skin: main\n");
	ct_write_config_str(EXTRAS);
	HW_CHECK(hm_load("named", &c) == ERR_OK, "a named skin[0]: ERR_OK");
	ct_home(want, sizeof(want), ".hermes");
	hm_check_count(&c, 4, "named");
	hm_check_skin(&c, 0, want, "main", "named");
	hm_check_skin(&c, 1, "/opt/one", "s1", "named");
	hm_check_skin(&c, 2, "/opt/two", "s2", "named");
	hm_check_skin(&c, 3, "/opt/three", "s3", "named");
}

int	main(void)
{
	hw_session_begin();
	no_file();
	yaml_is_folder();
	yaml_without_name();
	env_home_without_file();
	nothing_left();
	named_stays();
	return (hw_done());
}
