/* B6 (B5 for yazi): a write that fails (the yazi folder is a file):
** ERR_IO returned, err one line naming the target and the first file's
** path, no "wrote" line. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	FILE		*f;

	hw_session_begin();
	snprintf(dir, sizeof(dir), "%s/yazi", getenv("XDG_CONFIG_HOME"));
	f = fopen(dir, "w");
	if (f == NULL)
		hw_skip("test setup: could not make the blocking file");
	fclose(f);
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_yazi(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO (files_write's error)");
	snprintf(path, sizeof(path), "%s/yazi/flavors/huewire.yazi/flavor.toml",
		getenv("XDG_CONFIG_HOME"));
	HW_CHECK(at_names_besides(t.log.err.data, "yazi", path),
		"err does not name the target (besides in the path)");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the "
		"path (flavor.toml, the first file)");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file "
		"was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
