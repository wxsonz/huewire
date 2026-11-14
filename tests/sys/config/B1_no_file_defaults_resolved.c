/* B1: no config file: the defaults, ~/.claude resolved under $HOME, ERR_OK.
** sys/config/CONTRACT.md */
#include "config_test.h"

static void	check_defaults(const char *what, bool want_exists)
{
	t_config	c;
	t_text		err;
	t_err		r;
	char		want[PATH_MAX_LEN];

	err = ct_reset(&c);
	r = config_load(&c, &err);
	if (r != ERR_OK)
		fprintf(stderr, "%s: config_load returned %d (err: %s)\n",
			what, (int)r, g_err_buf);
	HW_CHECK(r == ERR_OK, "no config file is ERR_OK");
	if (r != ERR_OK)
		return ;
	ct_check_default_settings(&c);
	ct_home(want, sizeof(want), ".claude");
	if (c.naccounts >= 1)
	{
		if (strcmp(c.account[0].dir, want) != 0)
			fprintf(stderr, "%s: dir '%.200s', want '%s'\n",
				what, c.account[0].dir, want);
		HW_CHECK(strcmp(c.account[0].dir, want) == 0,
			"default account is $HOME/.claude");
		HW_CHECK(c.account[0].exists == want_exists,
			"exists says whether $HOME/.claude is a directory");
	}
}

int	main(void)
{
	char	path[PATH_MAX_LEN];

	hw_session_begin();
	/* no huewire folder at all */
	check_defaults("no huewire folder", false);
	/* the folder, but no config.toml in it */
	ct_mkdir_huewire();
	check_defaults("empty huewire folder", false);
	/* XDG_CONFIG_HOME itself missing */
	snprintf(path, sizeof(path), "%s/huewire", ct_env("XDG_CONFIG_HOME"));
	rmdir(path);
	rmdir(ct_env("XDG_CONFIG_HOME"));
	check_defaults("no XDG_CONFIG_HOME folder", false);
	/* ~/.claude is there: exists */
	ct_home(path, sizeof(path), ".claude");
	mkdir(path, 0755);
	check_defaults("with ~/.claude", true);
	return (hw_done());
}
