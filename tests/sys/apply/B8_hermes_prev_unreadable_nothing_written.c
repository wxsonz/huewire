/* B8: a skin file that can't be read (a directory): ERR_IO, err names
** it, nothing is written (not the other skin), no
** "wrote" line, nothing recorded. */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	char						path[PATH_MAX_LEN];
	char						other[PATH_MAX_LEN];
	struct stat					st;

	hw_session_begin();
	ah_config(&c, 2, names, "");
	ah_put_skin(0, "alpha", "x\n", 2);
	ah_skin_path(path, sizeof(path), 0, "alpha");
	unlink(path);
	if (mkdir(path, 0755) != 0)
		hw_skip("test setup: could not make the directory");
	s = at_single(6);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_IO,
		"apply_run is not ERR_IO on a skin that is a directory");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the skin");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file "
		"was written");
	ah_skin_path(other, sizeof(other), 1, "beta");
	HW_CHECK(!at_exists(other), "the other skin was written");
	HW_CHECK(stat(path, &st) == 0 && S_ISDIR(st.st_mode),
		"the directory was replaced");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
