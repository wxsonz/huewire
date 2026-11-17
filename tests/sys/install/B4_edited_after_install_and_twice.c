/* B4: edit a file after install, then uninstall: the edit stays, only
** huewire's line goes, and out reports changed since install. uninstall
** twice = once; no record = ERR_OK. */
#include "install_test.h"

int	main(void)
{
	char	tmux_cfg[PATH_MAX_LEN];
	char	ghostty_cfg[PATH_MAX_LEN];
	char	mako_cfg[PATH_MAX_LEN];
	char	fuzzel_cfg[PATH_MAX_LEN];
	char	buf[8192];
	char	*got;
	size_t	len;
	t_tlog	tl;

	hw_session_begin();
	at_write_config("targets = [\"tmux\", \"ghostty\", "
		"\"mako\", \"fuzzel\"]\n");
	/* tmux, ghostty, fuzzel existed; mako did not exist */
	it_cpath(tmux_cfg, sizeof(tmux_cfg), "tmux/tmux.conf");
	it_write(tmux_cfg, "set -g mouse on\n", 16);
	it_cpath(ghostty_cfg, sizeof(ghostty_cfg), "ghostty/config");
	it_write(ghostty_cfg, "font-size = 12\n", 15);
	it_cpath(fuzzel_cfg, sizeof(fuzzel_cfg), "fuzzel/fuzzel.ini");
	it_write(fuzzel_cfg, "[main]\nterminal=foot\n", 21);
	it_cpath(mako_cfg, sizeof(mako_cfg), "mako/config");

	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");

	/* post-install user edits to all four files */
	got = at_read(tmux_cfg, &len);
	HW_CHECK(got != NULL, "read tmux");
	snprintf(buf, sizeof(buf), "# later edit\n%s", got);
	free(got);
	it_write(tmux_cfg, buf, strlen(buf));

	got = at_read(ghostty_cfg, &len);
	HW_CHECK(got != NULL, "read ghostty");
	snprintf(buf, sizeof(buf), "%sfont-family = mono\n", got);
	free(got);
	it_write(ghostty_cfg, buf, strlen(buf));

	got = at_read(mako_cfg, &len);
	HW_CHECK(got != NULL, "read mako");
	snprintf(buf, sizeof(buf), "%sfont=sans\n", got);
	free(got);
	it_write(mako_cfg, buf, strlen(buf));

	got = at_read(fuzzel_cfg, &len);
	HW_CHECK(got != NULL, "read fuzzel");
	snprintf(buf, sizeof(buf), "%sprompt=\"> \"\n", got);
	free(got);
	it_write(fuzzel_cfg, buf, strlen(buf));

	/* uninstall: keeps user edits, strips huewire lines, says changed */
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");
	HW_CHECK(it_lines(tl.out, "tmux: ") == 1
		&& strstr(tl.out,
			"changed since install: took out huewire's lines only") != NULL,
		"missing changed-since-install message for tmux");
	HW_CHECK(strstr(tl.out, "ghostty: ") != NULL
		&& strstr(tl.out, "mako: ") != NULL
		&& strstr(tl.out, "fuzzel: ") != NULL,
		"missing changed-since-install messages");

	HW_CHECK(it_same_bytes(tmux_cfg, "# later edit\nset -g mouse on\n", 29),
		"tmux edit lost or huewire line left");
	HW_CHECK(it_same_bytes(ghostty_cfg, "font-size = 12\nfont-family = mono\n",
			34), "ghostty edit lost or huewire line left");
	HW_CHECK(it_same_bytes(mako_cfg, "font=sans\n", 10),
		"mako edit lost (should not delete edited file)");
	HW_CHECK(it_same_bytes(fuzzel_cfg, "[main]\nterminal=foot\nprompt=\"> \"\n",
			33), "fuzzel edit lost or huewire line left");

	/* second uninstall: no record -> ERR_OK, nothing printed */
	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "second uninstall failed");
	HW_CHECK(tl.log.out.len == 0 && tl.log.err.len == 0,
		"second uninstall should print nothing");
	return (hw_done());
}
