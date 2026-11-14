/* B6 (B5 for fuzzel): a write that fails (the fuzzel folder is a file):
** ERR_IO returned, err one line naming the target and the path, no
** "wrote" line. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	FILE		*f;

	hw_session_begin();
	snprintf(dir, sizeof(dir), "%s/fuzzel", getenv("XDG_CONFIG_HOME"));
	f = fopen(dir, "w");
	if (f == NULL)
		hw_skip("test setup: could not make the blocking file");
	fclose(f);
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_fuzzel(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO (files_write's error)");
	at_fpath(path, sizeof(path));
	HW_CHECK(strstr(t.log.err.data, "fuzzel") != NULL, "err does not name "
		"the target");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the "
		"path");
	HW_CHECK(t.log.err.len > 0 && t.log.err.data[t.log.err.len - 1] == '\n'
		&& strchr(t.log.err.data, '\n') == t.log.err.data + t.log.err.len - 1,
		"err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says the file "
		"was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
