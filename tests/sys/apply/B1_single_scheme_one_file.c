/* B1: first run (one scheme): huewire.conf written, then the action ran
** and is recorded. */
#include "apply_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		want[PATH_MAX_LEN * 3 + 64];
	char		path[PATH_MAX_LEN];
	char		action[PATH_MAX_LEN * 2];
	char		*rec;
	size_t		len;

	hw_session_begin();
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	at_path(path, sizeof(path), "huewire.conf");
	at_action(action, sizeof(action));
	HW_CHECK(at_exists(path), "huewire.conf not written");
	snprintf(want, sizeof(want), "wrote %s\nran %s\n", path, action);
	HW_CHECK(at_same(t.log.out.data, want, "out"), "out is not one wrote "
		"line then one ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	snprintf(want, sizeof(want), "%s\n", action);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record file does not hold exactly the action");
	free(rec);
	return (hw_done());
}
