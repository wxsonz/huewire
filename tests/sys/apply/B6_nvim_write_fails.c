/* B6 (B5 for nvim): a write that fails (the nvim folder is a file):
** ERR_IO returned, err one line naming the target and the first file's
** path, no "wrote" line. */
#include "nvim_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		path[PATH_MAX_LEN];
	FILE		*f;

	hw_session_begin();
	at_npath_cfg(dir, sizeof(dir), "nvim");
	f = fopen(dir, "w");
	if (f == NULL)
		hw_skip("test setup: could not make the blocking file");
	fclose(f);
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_nvim(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO (files_write's error)");
	at_npath_cfg(path, sizeof(path), "nvim/lua/huewire_palette.lua");
	HW_CHECK(at_names_besides(t.log.err.data, "nvim", path),
		"err does not name the target (besides in the path)");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the "
		"path (huewire_palette.lua, the first file)");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file "
		"was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
