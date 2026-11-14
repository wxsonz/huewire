/* B5: a write that fails (the tmux folder is a file): that error
** (ERR_IO) returned, err names the target and the path, nothing run. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	t_err		e;
	FILE		*f;

	hw_session_begin();
	snprintf(dir, sizeof(dir), "%s/tmux", getenv("XDG_CONFIG_HOME"));
	f = fopen(dir, "w");
	if (f == NULL)
		hw_skip("test setup: could not make the blocking file");
	fclose(f);
	s = at_single(9);
	at_log_init(&t);
	e = apply_run(at_tmux(), &s, &t.log);
	HW_CHECK(e == ERR_IO, "apply_run is not ERR_IO (files_write's error)");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(strstr(t.log.err.data, "tmux") != NULL, "err does not name "
		"the target");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the "
		"path");
	HW_CHECK(t.log.err.len > 0 && t.log.err.data[t.log.err.len - 1] == '\n'
		&& strchr(t.log.err.data, '\n') == t.log.err.data + t.log.err.len - 1,
		"err is not one line");
	HW_CHECK(strstr(t.log.out.data, "ran ") == NULL, "out says an action ran");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
