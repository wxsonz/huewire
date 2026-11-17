/* B2: the actions: none when the scheme and the style are the slot; only
** plasma-apply-desktoptheme <slot> when only the style differs; only
** plasma-apply-colorscheme <slot> when only the scheme does; both, the
** colours first, from "" (must_act set when there is any). The files do
** not depend on what is shown. core/kde/CONTRACT.md */
#include "kde_test.h"

static char	g_buf[TT_BUF];

static void	action(const t_render *r, uint32_t a, const char *tool,
	const char *slot)
{
	HW_CHECK(r->action[a].argc == 2, "action has exactly 2 arguments");
	HW_CHECK(render_arg(r, a, 0) && strcmp(render_arg(r, a, 0), tool) == 0,
		"argument 0 is the tool");
	HW_CHECK(render_arg(r, a, 1) && strcmp(render_arg(r, a, 1), slot) == 0,
		"argument 1 is the slot");
	HW_CHECK(render_arg(r, a, 2) == NULL, "no third argument");
}

/* the actions for the scheme and style shown, slot `slot` to render */
static t_render	run(const char *scheme, const char *style, uint32_t slot)
{
	static t_schemes	s;
	t_kde_in			k;
	t_config			cfg;
	t_target_in			in;
	t_render			r;

	tt_pair(&s);
	k = tt_kde(scheme, style, slot);
	cfg = tt_cfg(true);
	in = tt_in(&s, &k, &cfg);
	r = render_init(g_buf, sizeof(g_buf));
	tt_not_built(kde_render(&in, &r));
	HW_CHECK(r.err == ERR_OK, "ERR_OK");
	/* the four, then what was shown before when it is not ours */
	HW_CHECK(r.nfiles == 4u + (scheme[0] && strncmp(scheme, "Huewire", 7) ? 1u : 0u)
		+ (strncmp(style, "Huewire", 7) != 0 ? 1u : 0u), "the files, whatever is shown");
	HW_CHECK(!r.open, "no file left open");
	return (r);
}

int	main(void)
{
	t_render	r;

	r = run("HuewireA", "HuewireA", KDE_SLOT_A);
	HW_CHECK(r.nactions == 0 && !r.must_act, "both are the slot: nothing");
	r = run("HuewireB", "HuewireB", KDE_SLOT_B);
	HW_CHECK(r.nactions == 0 && !r.must_act, "slot B, both B: nothing");
	r = run("HuewireA", "Breeze", KDE_SLOT_A);
	HW_CHECK(r.nactions == 1 && r.must_act, "only the style differs: one");
	if (r.nactions == 1)
		action(&r, 0, "plasma-apply-desktoptheme", "HuewireA");
	r = run("HuewireA", "", KDE_SLOT_A);
	HW_CHECK(r.nactions == 1 && r.must_act, "style unset: one");
	if (r.nactions == 1)
		action(&r, 0, "plasma-apply-desktoptheme", "HuewireA");
	r = run("BreezeDark", "HuewireA", KDE_SLOT_A);
	HW_CHECK(r.nactions == 1 && r.must_act, "only the scheme differs: one");
	if (r.nactions == 1)
		action(&r, 0, "plasma-apply-colorscheme", "HuewireA");
	r = run("", "", KDE_SLOT_A);
	HW_CHECK(r.nactions == 2 && r.must_act, "from \"\": both, must_act");
	if (r.nactions == 2)
	{
		action(&r, 0, "plasma-apply-colorscheme", "HuewireA");
		action(&r, 1, "plasma-apply-desktoptheme", "HuewireA");
	}
	r = run("HuewireA", "HuewireA", KDE_SLOT_B);
	HW_CHECK(r.nactions == 2 && r.must_act, "A shown, B to show: both");
	if (r.nactions == 2)
	{
		action(&r, 0, "plasma-apply-colorscheme", "HuewireB");
		action(&r, 1, "plasma-apply-desktoptheme", "HuewireB");
	}
	r = run("Breeze", "default", KDE_SLOT_B);
	HW_CHECK(r.nactions == 2 && r.must_act, "neither ours: both for B");
	return (hw_done());
}
