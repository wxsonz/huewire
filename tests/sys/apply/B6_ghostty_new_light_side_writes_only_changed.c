/* B6 (B3 for ghostty): a pair, then the same dark side with a new light
** side: only huewire-light is written (huewire.conf's theme line names
** the same paths, so it keeps its bytes); the action runs. */
#include "apply_test.h"

static const char	*g_names[3] = {
	"huewire-light", "huewire-dark", "huewire.conf"};

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	char		path[3][PATH_MAX_LEN];
	ino_t		ino[3];
	struct stat	st;
	char		want[PATH_MAX_LEN * 2 + 1100];
	char		action[1024];
	char		*rec;
	size_t		len;
	int			k;

	hw_session_begin();
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	at_log_init(&t);
	HW_CHECK(apply_run(at_ghostty(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	for (k = 0; k < 3; k++)
	{
		at_gpath(path[k], sizeof(path[k]), g_names[k]);
		ino[k] = 0;
		if (stat(path[k], &st) == 0)
			ino[k] = st.st_ino;
		at_age(path[k]);
	}
	at_log_init(&t);
	HW_CHECK(apply_run(at_ghostty(), &b, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	at_gaction(action, sizeof(action));
	snprintf(want, sizeof(want), "wrote %s\nran %s\n", path[0], action);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not huewire-light's wrote line, then the ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!at_untouched(path[0], ino[0]) && at_exists(path[0]),
		"huewire-light was not rewritten");
	HW_CHECK(at_untouched(path[1], ino[1]), "huewire-dark was rewritten");
	HW_CHECK(at_untouched(path[2], ino[2]), "huewire.conf was rewritten");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	snprintf(want, sizeof(want), "%s\n%s\n", action, action);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record does not hold the action once per run");
	free(rec);
	return (hw_done());
}
