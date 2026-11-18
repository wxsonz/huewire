/* B5 (and B1): no config folder (XDG_CONFIG_HOME and HOME both unset,
** empty or relative), or one whose config.toml path overflows PATH_MAX_LEN:
** an error and an err line, out holds the defaults. The contract names no
** code, so this tests what the code does now: ERR_NOT_FOUND for the first,
** and for the second whatever sys/paths or sys/config gives (not ERR_OK).
** sys/config/CONTRACT.md */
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

static void	no_folder(const char *what, const char *xdg, const char *home)
{
	t_config	c;
	t_err		r;

	if (xdg == NULL)
		unsetenv("XDG_CONFIG_HOME");
	else
		setenv("XDG_CONFIG_HOME", xdg, 1);
	if (home == NULL)
		unsetenv("HOME");
	else
		setenv("HOME", home, 1);
	r = load(what, &c);
	HW_CHECK(r == ERR_NOT_FOUND, "no config folder: ERR_NOT_FOUND");
	HW_CHECK(g_err_buf[0] != '\0', "no config folder: an err line");
	HW_CHECK(ct_has(g_err_buf, "config folder"), "err names the config folder");
	HW_CHECK(g_err_buf[strlen(g_err_buf) - 1] == '\n',
		"the err line ends with a newline");
	ct_check_default_settings(&c);
}

static void	path_overflow(const char *what, size_t len)
{
	static char	xdg[2 * PATH_MAX_LEN];
	t_config	c;
	t_err		r;

	xdg[0] = '/';
	memset(xdg + 1, 'x', len - 1);
	xdg[len] = '\0';
	setenv("XDG_CONFIG_HOME", xdg, 1);
	r = load(what, &c);
	HW_CHECK(r != ERR_OK, "a config path over PATH_MAX_LEN: an error");
	HW_CHECK(g_err_buf[0] != '\0', "a config path over PATH_MAX_LEN: err line");
	HW_CHECK(ct_has(g_err_buf, "config folder"), "err names the config folder");
	ct_check_default_settings(&c);
}

int	main(void)
{
	char	saved_home[PATH_MAX_LEN];
	char	saved_xdg[PATH_MAX_LEN];

	hw_session_begin();
	snprintf(saved_home, sizeof(saved_home), "%s", ct_env("HOME"));
	snprintf(saved_xdg, sizeof(saved_xdg), "%s", ct_env("XDG_CONFIG_HOME"));
	no_folder("both unset", NULL, NULL);
	no_folder("both empty", "", "");
	no_folder("both relative", "rel/cfg", "rel/home");
	no_folder("xdg unset, home relative", NULL, "h/me");
	/* "/huewire/config.toml" is 20 bytes: with the NUL, a folder of 4076
	** overflows (the folder fits, the file doesn't), 4075 would fit */
	path_overflow("config.toml path too long", PATH_MAX_LEN - 20);
	path_overflow("XDG_CONFIG_HOME itself too long", PATH_MAX_LEN + 500);
	setenv("HOME", saved_home, 1);
	setenv("XDG_CONFIG_HOME", saved_xdg, 1);
	return (hw_done());
}
