/* B8: a skin file over 1 MiB: ERR_BAD_INPUT, err names the skin file,
** nothing is written (not the big one, not the other skin), no
** "wrote" line, nothing recorded. */
#include "hermes_test.h"

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	char						*big;
	size_t						n;
	char						path[PATH_MAX_LEN];
	char						other[PATH_MAX_LEN];
	size_t						len;
	char						*after;

	hw_session_begin();
	ah_config(&c, 2, names, "");
	n = AH_PREV_CAP + 1;
	big = malloc(n);
	if (big == NULL)
		hw_skip("test setup: no memory");
	memset(big, 'x', n);
	ah_put_skin(1, "beta", big, n);
	free(big);
	s = at_single(5);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_BAD_INPUT,
		"apply_run is not ERR_BAD_INPUT on a skin over 1 MiB");
	ah_skin_path(path, sizeof(path), 1, "beta");
	HW_CHECK(strstr(t.log.err.data, path) != NULL, "err does not name the skin");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file "
		"was written");
	ah_skin_path(other, sizeof(other), 0, "alpha");
	HW_CHECK(!at_exists(other), "the other skin was written");
	after = at_read(path, &len);
	HW_CHECK(after != NULL && len == n && after[0] == 'x',
		"the big skin file was changed");
	free(after);
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
	return (hw_done());
}
