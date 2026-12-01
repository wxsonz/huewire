/* B2: a pair: two rules, .theme-light from the light scheme, then the
** dark selectors from the dark one; pair_side changes nothing.
** core/vesktop/CONTRACT.md */
#include "vesktop_test.h"

#define SEL_DARK ".theme-dark,\n.theme-darker,\n.theme-midnight"

static char	g_a[TT_BUF];
static char	g_b[TT_BUF];

int	main(void)
{
	static t_schemes	s;
	t_target_in			in;
	t_render			r;
	t_render			r2;
	const char			*light;
	const char			*dark;

	tt_pair(&s);
	in = tt_in(&s, TT_CONFIG);
	r = render_init(g_a, sizeof(g_a));
	HW_CHECK(vesktop_render(&in, &r) == ERR_OK, "ERR_OK");
	HW_CHECK(r.nfiles == 1 && r.nactions == 0, "one file, no action");
	light = tt_rule(render_data(&r, 0), ".theme-light");
	dark = tt_rule(render_data(&r, 0), SEL_DARK);
	HW_CHECK(light != NULL && dark != NULL && light < dark,
		"the light rule, then the dark one");
	if (light == NULL || dark == NULL)
		return (hw_done());
	HW_CHECK(tt_var_is(light, "text-default", s.scheme[0].role[ROLE_FG])
		&& tt_var_is(light, "chat-background", s.scheme[0].role[ROLE_BG]),
		"the light rule is the light scheme");
	HW_CHECK(tt_var_is(dark, "text-default", s.scheme[1].role[ROLE_FG])
		&& tt_var_is(dark, "chat-background", s.scheme[1].role[ROLE_BG]),
		"the dark rule is the dark scheme");
	in.pair_side = SIDE_LIGHT;
	r2 = render_init(g_b, sizeof(g_b));
	HW_CHECK(vesktop_render(&in, &r2) == ERR_OK
		&& r2.file[0].len == r.file[0].len
		&& memcmp(render_data(&r2, 0), render_data(&r, 0), r.file[0].len) == 0,
		"pair_side light renders the same file");
	HW_CHECK(!r.open && !r2.open, "no file left open");
	return (hw_done());
}
