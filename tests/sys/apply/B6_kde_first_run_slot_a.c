/* B6, B10 (B1 for kde): first run with kdeglobals and plasmarc writes slot A
** (HuewireA) plus kde-previous-scheme and kde-previous-style, emits wrote
** lines then both ran lines, and records both plasma-apply lines; a pair with
** kde_side = "light" uses the light side. */
#include "kde_test.h"

static void	check_run(const t_schemes *s, const t_config *cfg,
	bool first, const char *what)
{
	t_tlog		t;
	t_render	r;
	t_kde_in	k;
	char		*rbuf;
	char		want_out[AT_OUT_CAP];
	char		*rec;
	size_t		len;
	uint32_t	i;
	size_t		n;

	at_log_init(&t);
	HW_CHECK(apply_run(at_kde(), s, &t.log) == ERR_OK, what);
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	HW_CHECK(!t.log.reload_failed, "reload_failed is set");
	memset(&k, 0, sizeof(k));
	snprintf(k.scheme, sizeof(k.scheme), "BreezeDark");
	snprintf(k.style, sizeof(k.style), "Breeze");
	k.slot = KDE_SLOT_A;
	rbuf = ak_render(s, cfg, &k, &r);
	if (rbuf == NULL)
		return ;
	HW_CHECK(at_on_disk(&r), "files on disk are not kde_render's bytes");
	/* on a second run before apply succeeded, only the 3 theme-dependent files
	** change; plasmarc and kde-previous-* keep their bytes (B3) */
	want_out[0] = '\0';
	for (i = 0; i < (first ? r.nfiles : 3); i++)
	{
		n = strlen(want_out);
		snprintf(want_out + n, sizeof(want_out) - n,
			"wrote %s\n", render_path(&r, i));
	}
	n = strlen(want_out);
	snprintf(want_out + n, sizeof(want_out) - n,
		"ran plasma-apply-colorscheme HuewireA\n"
		"ran plasma-apply-desktoptheme HuewireA\n");
	HW_CHECK(at_same(t.log.out.data, want_out, what),
		"out is not expected wrote lines then both ran lines");
	rec = at_read(getenv("HUEWIRE_RECORD"), &len);
	HW_CHECK(rec != NULL && at_same(rec,
		"plasma-apply-colorscheme HuewireA\n"
		"plasma-apply-desktoptheme HuewireA\n", "record"),
		"record does not hold both plasma-apply lines");
	free(rec);
	free(rbuf);
}

int	main(void)
{
	t_schemes	s;
	t_config	cfg;

	hw_session_begin();
	ak_put_state("BreezeDark", "Breeze");
	memset(&cfg, 0, sizeof(cfg));
	cfg.kde_side = SIDE_DARK;
	cfg.kde_panel_shadow = true;
	s = at_single(5);
	check_run(&s, &cfg, true, "single first run");
	/* pair with kde_side = "light" uses the light side */
	unlink(getenv("HUEWIRE_RECORD"));
	at_write_config("kde_side = \"light\"\n");
	cfg.kde_side = SIDE_LIGHT;
	s = at_pair(11, 22);
	check_run(&s, &cfg, false, "pair light side");
	return (hw_done());
}
