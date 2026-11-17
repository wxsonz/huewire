/* B6, B9 (B4 for spicetify): with HUEWIRE_RECORD unset and a failing fake
** spicetify in PATH (or no spicetify in PATH), reload_failed is set, err
** names the failure, both actions still run when spicetify exists, and the
** live DevTools step never runs. */
#include "spicetify_test.h"

t_err	devtools_evaluate(uint16_t port, const char *match, const char *expr,
	uint32_t *ok_pages)
{
	(void)port;
	(void)match;
	(void)expr;
	*ok_pages = 0;
	HW_CHECK(0, "devtools_evaluate ran after a failed spicetify action");
	return (ERR_OK);
}

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	char		ran[700];
	char		ini[PATH_MAX_LEN];
	char		css[PATH_MAX_LEN];
	char		want[2 * PATH_MAX_LEN + 256];
	char		*log;
	size_t		len;

	hw_session_begin();
	as_file_path(ini, sizeof(ini), "color.ini");
	as_file_path(css, sizeof(css), "user.css");
	/* 1. fake spicetify exits 3: both actions run, no live step */
	at_fake_path("spicetify", 3, ran, sizeof(ran));
	s = at_single(7);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when spicetify fails");
	HW_CHECK(t.log.reload_failed, "reload_failed is not set");
	snprintf(want, sizeof(want), "huewire: spicetify: %s failed (exit 3)\n",
		AS_ACT_CONFIG);
	HW_CHECK(at_same(t.log.err.data, want, "err"),
		"err does not name the failed action and its exit code");
	snprintf(want, sizeof(want), "wrote %s\nwrote %s\n", ini, css);
	HW_CHECK(at_same(t.log.out.data, want, "out"),
		"out is not only the two wrote lines");
	log = at_read(ran, &len);
	snprintf(want, sizeof(want), "%s\n%s\n",
		AS_ACT_CONFIG + strlen("spicetify "),
		AS_ACT_BACKUP + strlen("spicetify "));
	HW_CHECK(log != NULL && at_same(log, want, "fake spicetify args"),
		"both spicetify actions did not run");
	free(log);
	/* 2. missing spicetify: not found, no live step */
	snprintf(ran, sizeof(ran), "%s/bin/spicetify", g_hw_session);
	unlink(ran);
	at_fake_path(NULL, 0, NULL, 0);
	s = at_single(8);
	at_log_init(&t);
	HW_CHECK(apply_run(at_spicetify(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK when spicetify is missing");
	HW_CHECK(t.log.reload_failed, "reload_failed not set when missing");
	HW_CHECK(at_same(t.log.err.data,
		"huewire: spicetify not found; spicetify not reloaded\n", "err"),
		"err does not say spicetify was not found");
	setenv("PATH", "/usr/bin:/bin", 1);
	return (hw_done());
}
