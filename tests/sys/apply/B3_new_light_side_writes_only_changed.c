/* B3: a pair, then the same dark side with a new light side: "wrote"
** lines for the changed files only, in render order; the action runs. */
#include "apply_test.h"

static const char	*g_names[3] = {
	"huewire-light.conf", "huewire-dark.conf", "huewire.conf"};

int	main(void)
{
	t_schemes	a;
	t_schemes	b;
	t_tlog		t;
	char		path[3][PATH_MAX_LEN];
	char		*before[3];
	char		*after;
	size_t		blen[3];
	size_t		alen;
	ino_t		ino[3];
	struct stat	st;
	char		want[PATH_MAX_LEN * 5 + 64];
	char		action[PATH_MAX_LEN * 2];
	char		*rec;
	size_t		len;
	int			k;

	hw_session_begin();
	a = at_pair(10, 20);
	b = at_pair(30, 20);
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &a, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	for (k = 0; k < 3; k++)
	{
		at_path(path[k], sizeof(path[k]), g_names[k]);
		before[k] = at_read(path[k], &blen[k]);
		ino[k] = 0;
		if (stat(path[k], &st) == 0)
			ino[k] = st.st_ino;
		at_age(path[k]);
	}
	at_log_init(&t);
	HW_CHECK(apply_run(at_tmux(), &b, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	want[0] = '\0';
	for (k = 0; k < 3; k++)
	{
		after = at_read(path[k], &alen);
		if (before[k] == NULL || after == NULL || alen != blen[k]
			|| memcmp(after, before[k], alen) != 0)
			snprintf(want + strlen(want), sizeof(want) - strlen(want),
				"wrote %s\n", path[k]);
		else
			HW_CHECK(at_untouched(path[k], ino[k]),
				"a file with the same bytes was rewritten");
		free(after);
		free(before[k]);
	}
	HW_CHECK(strstr(want, "huewire-light.conf") != NULL,
		"the light file did not change with a new light side");
	HW_CHECK(strstr(want, "huewire-dark.conf") == NULL,
		"the dark file changed with the same dark side");
	at_action(action, sizeof(action));
	snprintf(want + strlen(want), sizeof(want) - strlen(want),
		"ran %s\n", action);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not the changed files' wrote lines, then the ran line");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	snprintf(want, sizeof(want), "%s\n%s\n", action, action);
	HW_CHECK(rec != NULL && at_same(rec, want, "record"),
		"the record does not hold the action once per run");
	free(rec);
	return (hw_done());
}
