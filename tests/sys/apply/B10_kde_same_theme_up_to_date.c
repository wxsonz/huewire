/* B6, B10 (B2 for kde): the same theme with HuewireA active is up to date,
** keeps all files untouched (mtime, inode), and records nothing. */
#include "kde_test.h"

int	main(void)
{
	t_schemes	s;
	t_tlog		t;
	t_render	r;
	t_config	cfg;
	t_kde_in	k;
	char		*rbuf;
	ino_t		ino[RENDER_FILES_MAX];
	uint32_t	i;

	hw_session_begin();
	ak_put_state("BreezeDark", "Breeze");
	s = at_single(3);
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK,
		"first apply_run is not ERR_OK");
	ak_put_state("HuewireA", "HuewireA");
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = true;
	memset(&k, 0, sizeof(k));
	snprintf(k.scheme, sizeof(k.scheme), "HuewireA");
	snprintf(k.style, sizeof(k.style), "HuewireA");
	k.slot = KDE_SLOT_A;
	rbuf = ak_render(&s, &cfg, &k, &r);
	if (rbuf == NULL)
		return (hw_done());
	at_age_all(&r, ino);
	unlink(getenv("HUEWIRE_RECORD"));
	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), &s, &t.log) == ERR_OK,
		"second apply_run is not ERR_OK");
	HW_CHECK(at_same(t.log.out.data, "up to date\n", "out"),
		"out is not \"up to date\"");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	for (i = 0; i < r.nfiles; i++)
		HW_CHECK(at_untouched(render_path(&r, i), ino[i]),
			"a kde file was rewritten on an up-to-date run");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")),
		"something was recorded on an up-to-date run");
	free(rbuf);
	return (hw_done());
}
