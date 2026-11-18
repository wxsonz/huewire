/* B4: one err line per apply_run, naming the first failure: kde has two
** actions. (a) both exit non-zero (3, then 4): both run, err is the one line
** for the first (plasma-apply-colorscheme, exit 3). (b) the first tool is
** missing and the second exits 5: both are tried, err is the one "not found"
** line for the first. reload_failed set and ERR_OK each time. */
#include "kde_test.h"

static void	check_one(t_schemes *y, const char *want_err, const char *what)
{
	t_tlog	t;

	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), y, &t.log) == ERR_OK, what);
	HW_CHECK(t.log.reload_failed, "reload_failed not set");
	HW_CHECK(at_one_line(&t.log.err), "err is not exactly one line");
	HW_CHECK(at_same(t.log.err.data, want_err, "err"), what);
}

int	main(void)
{
	t_schemes	x;
	t_schemes	y;
	t_tlog		t;
	char		bin[600];
	char		ran_dt[700];
	char		body[1024];
	char		*log;
	size_t		len;

	hw_session_begin();
	x = at_single(1);
	y = at_single(2);
	ak_put_state("BreezeDark", "Breeze");
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &x, &t.log) == ERR_OK, "X on A");
	ak_put_state("HuewireA", "HuewireA");
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(ran_dt, sizeof(ran_dt), "%s/dt-ran", g_hw_session);
	ak_mkdir_p(bin);
	ak_make_tool(bin, "plasma-apply-colorscheme", "exit 3");
	snprintf(body, sizeof(body),
		"printf '%%s\\n' \"$*\" >> '%s'\nexit 4", ran_dt);
	ak_make_tool(bin, "plasma-apply-desktoptheme", body);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	/* (a) both fail */
	check_one(&y, "huewire: kde: plasma-apply-colorscheme HuewireB failed "
		"(exit 3)\n", "(a) err is not the first failure's line alone");
	log = at_read(ran_dt, &len);
	HW_CHECK(log != NULL && at_same(log, "HuewireB\n", "desktoptheme ran"),
		"(a) the second action did not run");
	free(log);
	/* (b) the first tool is missing, the second fails */
	unlink(ran_dt);
	{
		char	cs[700];

		snprintf(cs, sizeof(cs), "%s/plasma-apply-colorscheme", bin);
		unlink(cs);
	}
	check_one(&y, "huewire: plasma-apply-colorscheme not found; kde not "
		"reloaded\n", "(b) err is not the one not-found line");
	log = at_read(ran_dt, &len);
	HW_CHECK(log != NULL, "(b) the second action did not run");
	free(log);
	return (hw_done());
}
