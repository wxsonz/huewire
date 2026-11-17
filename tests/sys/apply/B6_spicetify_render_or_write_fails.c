/* B6 (B5 for spicetify): a render failure (count 0 or 3) or a write failure
** (Themes is a file) returns that error, names spicetify in err (and the
** path for a write failure), and runs no action and no live step. */
#include "spicetify_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		dir[PATH_MAX_LEN];
	char		ini[PATH_MAX_LEN];
	FILE		*f;

	hw_session_begin();
	s = at_single(1);
	s.count = 0;
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_BAD_INPUT,
		"count 0: apply_run is not ERR_BAD_INPUT");
	HW_CHECK(strstr(t.log.err.data, "spicetify") != NULL,
		"render err does not name spicetify");
	HW_CHECK(at_one_line(&t.log.err), "render err is not one line");
	HW_CHECK(t.log.out.len == 0, "render failure wrote to out");
	HW_CHECK(as_none_written(), "render failure wrote a file");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"render failure recorded an action or live step");
	/* write failure: <config>/spicetify/Themes is a regular file */
	snprintf(dir, sizeof(dir), "%s/spicetify", getenv("XDG_CONFIG_HOME"));
	mkdir(dir, 0755);
	strncat(dir, "/Themes", sizeof(dir) - strlen(dir) - 1);
	f = fopen(dir, "w");
	if (f == NULL)
		hw_skip("test setup: could not make blocking Themes file");
	fclose(f);
	s = at_single(2);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_IO,
		"write failure: apply_run is not ERR_IO");
	as_file_path(ini, sizeof(ini), "color.ini");
	HW_CHECK(strstr(t.log.err.data, "spicetify") != NULL,
		"write err does not name spicetify");
	HW_CHECK(strstr(t.log.err.data, ini) != NULL,
		"write err does not name color.ini");
	HW_CHECK(at_one_line(&t.log.err), "write err is not one line");
	HW_CHECK(t.log.out.len == 0, "write failure wrote to out");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"write failure recorded an action or live step");
	return (hw_done());
}
