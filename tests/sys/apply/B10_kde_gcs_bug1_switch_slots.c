/* B10 (gcs bug 1, must_act): X with A active, then Y (B written and applied),
** then X with B active: A is not rewritten, out has no wrote lines and is not
** "up to date", and plasma-apply-colorscheme HuewireA (and desktoptheme) are
** recorded. */
#include "kde_test.h"

static void	check_untouched_all(const t_render *r, const ino_t *ino,
	const char *msg)
{
	uint32_t	i;

	for (i = 0; i < r->nfiles; i++)
		HW_CHECK(at_untouched(render_path(r, i), ino[i]), msg);
}

int	main(void)
{
	t_schemes	x;
	t_schemes	y;
	t_tlog		t;
	t_config	cfg;
	t_kde_in	ka;
	t_kde_in	kb;
	t_render	ra;
	t_render	rb;
	char		*buf_a;
	char		*buf_b;
	ino_t		ino_a[RENDER_FILES_MAX];
	ino_t		ino_b[RENDER_FILES_MAX];
	char		want_out[AT_OUT_CAP];
	char		*rec;
	size_t		len;

	hw_session_begin();
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = true;
	x = at_single(10);
	y = at_single(20);
	/* 1. X first run -> slot A written and applied */
	ak_put_state("BreezeDark", "Breeze");
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &x, &t.log) == ERR_OK, "X first run");
	ak_put_state("HuewireA", "HuewireA");
	memset(&ka, 0, sizeof(ka));
	snprintf(ka.scheme, sizeof(ka.scheme), "HuewireA");
	snprintf(ka.style, sizeof(ka.style), "HuewireA");
	ka.slot = KDE_SLOT_A;
	buf_a = ak_render(&x, &cfg, &ka, &ra);
	if (buf_a == NULL)
		return (hw_done());
	at_age_all(&ra, ino_a);
	/* 2. Y with A active -> slot B written and applied; A untouched */
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &y, &t.log) == ERR_OK, "Y on B");
	HW_CHECK(t.log.err.len == 0, "Y err");
	check_untouched_all(&ra, ino_a, "slot A was touched when switching to Y");
	memset(&kb, 0, sizeof(kb));
	snprintf(kb.scheme, sizeof(kb.scheme), "HuewireA");
	snprintf(kb.style, sizeof(kb.style), "HuewireA");
	kb.slot = KDE_SLOT_B;
	buf_b = ak_render(&y, &cfg, &kb, &rb);
	if (buf_b == NULL)
	{
		free(buf_a);
		return (hw_done());
	}
	HW_CHECK(at_on_disk(&rb), "slot B does not hold Y");
	ak_want_out(&rb, true, want_out, sizeof(want_out));
	HW_CHECK(at_same(t.log.out.data, want_out, "Y out"),
		"Y out is not wrote B then ran B");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec,
		"plasma-apply-colorscheme HuewireB\n"
		"plasma-apply-desktoptheme HuewireB\n", "Y record"),
		"Y did not record HuewireB actions");
	free(rec);
	/* 3. X with B active -> A not rewritten, HuewireA actions recorded */
	ak_put_state("HuewireB", "HuewireB");
	at_age_all(&ra, ino_a);
	at_age_all(&rb, ino_b);
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &x, &t.log) == ERR_OK, "X back on A");
	HW_CHECK(t.log.err.len == 0, "X back err");
	HW_CHECK(!t.log.reload_failed, "X back reload_failed");
	check_untouched_all(&ra, ino_a, "slot A was rewritten for X");
	check_untouched_all(&rb, ino_b, "slot B was touched when switching to X");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL,
		"out claimed a file was written");
	HW_CHECK(at_same(t.log.out.data,
		"ran plasma-apply-colorscheme HuewireA\n"
		"ran plasma-apply-desktoptheme HuewireA\n", "X back out"),
		"X back out did not report ran HuewireA without wrote");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec,
		"plasma-apply-colorscheme HuewireA\n"
		"plasma-apply-desktoptheme HuewireA\n", "X back record"),
		"X back did not record plasma-apply-colorscheme HuewireA");
	free(rec);
	free(buf_b);
	free(buf_a);
	return (hw_done());
}
