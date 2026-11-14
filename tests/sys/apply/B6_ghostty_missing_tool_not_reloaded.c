/* B6 (B4 for ghostty): no gdbus in PATH (an empty folder, HUEWIRE_RECORD
** unset): err is one "huewire: ... not found; not reloaded" line naming
** ghostty, reload_failed set; the file is still written. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		bin[600];
	char		path[PATH_MAX_LEN];
	const char	*e;

	hw_session_begin();
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	mkdir(bin, 0755);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	s = at_single(8);
	at_log_init(&t);
	(void)apply_run(at_ghostty(), &s, &t.log);
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	e = t.log.err.data;
	HW_CHECK(strncmp(e, "huewire: ", 9) == 0, "err does not start "
		"\"huewire: \"");
	HW_CHECK(strstr(e, "ghostty") != NULL, "err does not name ghostty");
	HW_CHECK(t.log.err.len >= 25 && strcmp(e + t.log.err.len - 25,
		" not found; not reloaded\n") == 0,
		"err does not end \" not found; not reloaded\"");
	HW_CHECK(strchr(e, '\n') == e + t.log.err.len - 1, "err is not one line");
	at_gpath(path, sizeof(path), "huewire.conf");
	HW_CHECK(at_exists(path), "ghostty/huewire.conf not written");
	return (hw_done());
}
