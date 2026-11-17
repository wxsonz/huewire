/* B6: every skin's home gets the ~ rule (a leading ~/ or a lone ~ is
** $HOME). sys/config/CONTRACT.md */
#include "hermes_test.h"

static void	skin0_tilde_home(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	hm_mkdir("t0");
	ct_write_config_str("hermes_home = \"~/t0\"\nhermes_skin = \"a\"\n");
	HW_CHECK(hm_load("skin[0] ~/t0", &c) == ERR_OK, "skin[0] ~/t0: ERR_OK");
	ct_home(want, sizeof(want), "t0");
	hm_check_count(&c, 1, "skin[0] ~/t0");
	hm_check_skin(&c, 0, want, "a", "skin[0] ~/t0");
}

static void	lone_tilde(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	ct_write_config_str("hermes_home = \"~\"\nhermes_skin = \"a\"\n");
	HW_CHECK(hm_load("skin[0] ~", &c) == ERR_OK, "skin[0] ~: ERR_OK");
	ct_home(want, sizeof(want), "");
	hm_check_count(&c, 1, "skin[0] ~");
	hm_check_skin(&c, 0, want, "a", "skin[0] ~");
}

/* each [[hermes_skins]] home: ~/x, ~, a plain path, ~other/x (not ours) */
static void	extra_skins(void)
{
	t_config	c;
	char		w1[PATH_MAX_LEN];
	char		w2[PATH_MAX_LEN];
	char		w3[PATH_MAX_LEN];

	ct_write_config_str("hermes_home = \"~/t0\"\nhermes_skin = \"a\"\n"
		"[[hermes_skins]]\nhome = \"~/t1\"\nskin = \"b\"\n"
		"[[hermes_skins]]\nhome = \"~\"\nskin = \"c\"\n"
		"[[hermes_skins]]\nhome = \"/opt/hermes\"\nskin = \"d\"\n"
		"[[hermes_skins]]\nhome = \"~other/h\"\nskin = \"e\"\n");
	HW_CHECK(hm_load("extras", &c) == ERR_OK, "extra skins: ERR_OK");
	ct_home(w1, sizeof(w1), "t0");
	ct_home(w2, sizeof(w2), "t1");
	ct_home(w3, sizeof(w3), "");
	hm_check_count(&c, 5, "extras");
	hm_check_skin(&c, 0, w1, "a", "extras");
	hm_check_skin(&c, 1, w2, "b", "extras");
	hm_check_skin(&c, 2, w3, "c", "extras");
	hm_check_skin(&c, 3, "/opt/hermes", "d", "extras");
	hm_check_skin(&c, 4, "~other/h", "e", "extras");
}

/* the default ~/.hermes: resolved, not left as "~/.hermes" */
static void	default_home_resolved(void)
{
	t_config	c;
	char		want[PATH_MAX_LEN];

	unsetenv("HERMES_HOME");
	hm_yaml(".hermes", "skin: forest\n");
	ct_write_config_str("[[hermes_skins]]\nhome = \"~/t1\"\nskin = \"b\"\n");
	HW_CHECK(hm_load("default home", &c) == ERR_OK, "default home: ERR_OK");
	ct_home(want, sizeof(want), ".hermes");
	hm_check_count(&c, 2, "default home");
	if (c.nskins >= 1)
		HW_CHECK(c.skin[0].home[0] != '~',
			"skin[0]'s default home has no ~ left");
	hm_check_skin(&c, 0, want, "forest", "default home");
}

int	main(void)
{
	hw_session_begin();
	skin0_tilde_home();
	lone_tilde();
	extra_skins();
	default_home_resolved();
	return (hw_done());
}
