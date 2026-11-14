/* B2: a second run with the same schemes: out "up to date", nothing
** written (mtimes, inodes kept), nothing run or recorded. */
#include "apply_test.h"

static const char	*g_names[3] = {
	"huewire-light.conf", "huewire-dark.conf", "huewire.conf"};

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		path[3][PATH_MAX_LEN];
	ino_t		ino[3];
	struct stat	st;
	char		action[PATH_MAX_LEN * 2];
	char		want[PATH_MAX_LEN * 2 + 2];
	char		*rec;
	size_t		len;
	int			k;

	hw_session_begin();
	s = at_pair(3, 4);
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	for (k = 0; k < 3; k++)
	{
		at_path(path[k], sizeof(path[k]), g_names[k]);
		ino[k] = 0;
		if (stat(path[k], &st) == 0)
			ino[k] = st.st_ino;
		at_age(path[k]);
	}
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (k = 0; k < 3; k++)
		HW_CHECK(at_untouched(path[k], ino[k]), "a file was rewritten");
	at_action(action, sizeof(action));
	snprintf(want, sizeof(want), "%s\n", action);
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record does not hold exactly the first run's one action");
	free(rec);
	return (hw_done());
}
