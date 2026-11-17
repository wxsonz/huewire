/* B4 (yazi, claude, spicetify): edit a file after install, then uninstall:
** the edit stays, only huewire's value or flag goes, and out says changed
** since install. uninstall twice = once. */
#include "install_test.h"

#define YAZI_EDIT "[mgr]\nshow = 1\n[flavor]\nlight = \"huewire\"\n" \
	"dark = \"huewire\"\n"
#define YAZI_BACK "[mgr]\nshow = 1\n[flavor]\ndark = \"mine\"\n"
#define CLAUDE_EDIT "{\"model\": \"b\", \"theme\": \"custom:huewire\"}"
#define CLAUDE_BACK "{\"model\": \"b\", \"theme\": \"dark\"}"
#define DESK_EDIT "[Desktop Entry]\nExec=spotify " \
	"--remote-debugging-port=9223 %U\nName=Mine\n"
#define DESK_BACK "[Desktop Entry]\nExec=spotify %U\nName=Mine\n"

int	main(void)
{
	char	yazi[PATH_MAX_LEN];
	char	claude[PATH_MAX_LEN];
	char	desk[PATH_MAX_LEN];
	t_tlog	tl;

	hw_session_begin();
	it_write_config5();
	it_cpath(yazi, sizeof(yazi), "yazi/theme.toml");
	it_write(yazi, "[flavor]\ndark = \"mine\"\n", 22);
	at_hpath(claude, sizeof(claude), ".claude/settings.json");
	it_write(claude, "{\"model\": \"a\", \"theme\": \"dark\"}", 31);
	it_system_desktop("[Desktop Entry]\nExec=spotify %U\n");
	it_desktop_path(desk, sizeof(desk));
	at_log_init(&tl);
	HW_CHECK(install_run(&tl.log) == ERR_OK, "install failed");

	/* the user edits all three */
	it_write(yazi, YAZI_EDIT, strlen(YAZI_EDIT));
	it_write(claude, CLAUDE_EDIT, strlen(CLAUDE_EDIT));
	it_write(desk, DESK_EDIT, strlen(DESK_EDIT));

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "uninstall failed");
	HW_CHECK(it_lines(tl.out, "yazi: ") >= 1 && it_has(tl.out,
			"changed since install: took out huewire's lines only"),
		"no changed-since-install line");
	HW_CHECK(it_same_bytes(yazi, YAZI_BACK, strlen(YAZI_BACK)),
		"yazi: edit lost or huewire's value left");
	HW_CHECK(it_same_bytes(claude, CLAUDE_BACK, strlen(CLAUDE_BACK)),
		"claude: edit lost or huewire's theme left");
	HW_CHECK(it_same_bytes(desk, DESK_BACK, strlen(DESK_BACK)),
		"spotify.desktop: edit lost or flag left");
	HW_CHECK(it_lines(tl.out, "claude: ") == 1
		&& it_lines(tl.out, "spicetify: ") >= 1, "lines per app");

	at_log_init(&tl);
	HW_CHECK(uninstall_run(&tl.log) == ERR_OK, "second uninstall failed");
	HW_CHECK(tl.log.out.len == 0 && tl.log.err.len == 0,
		"second uninstall should print nothing");
	hw_session_end();
	return (hw_done());
}
