/* B4, B10 (must_act): a failed apply retried (same theme again, kdeglobals
** still on the old slot: slot files are not rewritten, and the apply line is
** recorded again). Also checks B4 (second action still runs when first exits
** non-zero, err names action and exit code, reload_failed set, ERR_OK). */
#include "kde_test.h"

int	main(void)
{
	t_schemes	x;
	t_schemes	y;
	t_tlog		t;
	t_config	cfg;
	t_kde_in	kb;
	t_render	rb;
	char		*buf_b;
	ino_t		ino_b[RENDER_FILES_MAX];
	char		bin[600];
	char		ran_cs[700];
	char		ran_dt[700];
	char		body[1024];
	char		*old_path;
	char		saved_path[4096];
	char		rec_path[PATH_MAX_LEN];
	char		*log;
	char		*rec;
	size_t		len;
	uint32_t	i;

	hw_session_begin();
	old_path = getenv("PATH");
	snprintf(saved_path, sizeof(saved_path), "%s", old_path ? old_path : "");
	snprintf(rec_path, sizeof(rec_path), "%s", getenv("HUEWIRE_RECORD"));
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = true;
	x = at_single(1);
	y = at_single(2);
	/* 1. X applied to slot A */
	ak_put_state("BreezeDark", "Breeze");
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &x, &t.log) == ERR_OK, "X on A");
	ak_put_state("HuewireA", "HuewireA");
	/* 2. Y runs with failing plasma-apply-colorscheme (exit 3) and
	** succeeding plasma-apply-desktoptheme (exit 0); HUEWIRE_RECORD unset */
	snprintf(bin, sizeof(bin), "%s/bin", g_hw_session);
	snprintf(ran_cs, sizeof(ran_cs), "%s/cs-ran", g_hw_session);
	snprintf(ran_dt, sizeof(ran_dt), "%s/dt-ran", g_hw_session);
	ak_mkdir_p(bin);
	snprintf(body, sizeof(body),
		"printf '%%s\\n' \"$*\" >> '%s'\nexit 3", ran_cs);
	ak_make_tool(bin, "plasma-apply-colorscheme", body);
	snprintf(body, sizeof(body),
		"printf '%%s\\n' \"$*\" >> '%s'\nexit 0", ran_dt);
	ak_make_tool(bin, "plasma-apply-desktoptheme", body);
	setenv("PATH", bin, 1);
	unsetenv("HUEWIRE_RECORD");
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &y, &t.log) == ERR_OK,
		"failed action still returns ERR_OK");
	HW_CHECK(t.log.reload_failed, "reload_failed not set");
	HW_CHECK(at_same(t.log.err.data,
		"huewire: kde: plasma-apply-colorscheme HuewireB failed (exit 3)\n",
		"err"), "err did not name failed plasma-apply-colorscheme");
	log = at_read(ran_dt, &len);
	HW_CHECK(log != NULL && at_same(log, "HuewireB\n", "desktoptheme ran"),
		"second action did not run after first failed");
	free(log);
	/* 3. Retry Y with kdeglobals still on HuewireA (style now HuewireB) */
	ak_put_state("HuewireA", "HuewireB");
	memset(&kb, 0, sizeof(kb));
	snprintf(kb.scheme, sizeof(kb.scheme), "HuewireA");
	snprintf(kb.style, sizeof(kb.style), "HuewireB");
	kb.slot = KDE_SLOT_B;
	buf_b = ak_render(&y, &cfg, &kb, &rb);
	if (buf_b == NULL)
		return (hw_done());
	at_age_all(&rb, ino_b);
	setenv("PATH", saved_path, 1);
	setenv("HUEWIRE_RECORD", rec_path, 1);
	unlink(rec_path);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &y, &t.log) == ERR_OK, "retry Y");
	HW_CHECK(t.log.err.len == 0, "retry Y err");
	HW_CHECK(!t.log.reload_failed, "retry Y reload_failed");
	for (i = 0; i < rb.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&rb, i), ino_b[i]),
			"slot B was rewritten on retry");
	HW_CHECK(at_same(t.log.out.data,
		"ran plasma-apply-colorscheme HuewireB\n", "retry out"),
		"retry out did not run plasma-apply-colorscheme HuewireB");
	rec = at_read(rec_path, &len);
	HW_CHECK(rec != NULL && at_same(rec,
		"plasma-apply-colorscheme HuewireB\n", "retry record"),
		"retry did not record plasma-apply-colorscheme HuewireB again");
	free(rec);
	free(buf_b);
	return (hw_done());
}
