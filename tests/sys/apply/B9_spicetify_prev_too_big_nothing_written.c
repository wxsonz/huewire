/* B9: config-xpui.ini over 1 MiB gives ERR_BAD_INPUT, and an unreadable
** config-xpui.ini (a directory) gives ERR_IO; err names the file, and
** nothing is written, run or recorded. */
#include "spicetify_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		*big;
	size_t		n;
	char		path[PATH_MAX_LEN];

	hw_session_begin();
	n = AS_PREV_CAP + 1;
	big = malloc(n);
	if (big == NULL)
		hw_skip("test setup: no memory");
	memset(big, 'a', n);
	as_put_ini(big, n);
	free(big);
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_BAD_INPUT,
		"apply_run is not ERR_BAD_INPUT on config-xpui.ini over 1 MiB");
	as_ini_path(path, sizeof(path));
	HW_CHECK(strstr(t.log.err.data, path) != NULL,
		"err does not name config-xpui.ini");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(t.log.out.len == 0, "out is not empty on a too-big ini");
	HW_CHECK(as_none_written(), "a file was written on a too-big ini");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"something was recorded on a too-big ini");
	/* unreadable config-xpui.ini (a directory): ERR_IO, nothing written */
	unlink(path);
	if (mkdir(path, 0755) != 0)
		hw_skip("test setup: could not make config-xpui.ini directory");
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO when config-xpui.ini is a directory");
	HW_CHECK(strstr(t.log.err.data, path) != NULL,
		"err does not name unreadable config-xpui.ini");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line on unreadable ini");
	HW_CHECK(t.log.out.len == 0, "out is not empty on unreadable ini");
	HW_CHECK(as_none_written(), "a file was written on unreadable ini");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"something was recorded on unreadable ini");
	return (hw_done());
}
