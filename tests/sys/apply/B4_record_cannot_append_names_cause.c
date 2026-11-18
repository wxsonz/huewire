/* B4 (the err line's cause): with HUEWIRE_RECORD set to a file that can't be
** appended to (its folder does not exist), the action is not run or recorded:
** err names the real cause, "could not be recorded", not "failed (exit 0)".
** The contract is silent on this; the text is what the code says now.
** apply_run is ERR_OK, reload_failed is set, the files are still written. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		want[PATH_MAX_LEN * 2 + 96];
	char		action[PATH_MAX_LEN * 2];
	char		path[PATH_MAX_LEN];
	char		rec[700];

	hw_session_begin();
	snprintf(rec, sizeof(rec), "%s/nonexistent-folder/record", g_hw_session);
	setenv("HUEWIRE_RECORD", rec, 1);
	s = at_single(9);
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when the record can't be appended");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	at_action(action, sizeof(action));
	snprintf(want, sizeof(want),
		"huewire: tmux: %s could not be recorded (exit 0)\n", action);
	HW_CHECK(at_same(t.log.err.data, want, "err"),
		"err does not say the action could not be recorded");
	HW_CHECK(strstr(t.log.err.data, "failed") == NULL,
		"err still says failed");
	HW_CHECK(strstr(t.log.out.data, "ran ") == NULL, "out says ran");
	at_path(path, sizeof(path), "huewire.conf");
	HW_CHECK(at_exists(path), "huewire.conf not written");
	HW_CHECK(!at_exists(rec), "the record file exists");
	return (hw_done());
}
