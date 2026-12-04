/* B2: a pair renders the dark scheme; with pair_side SIDE_LIGHT, the light
** one. core/sway/CONTRACT.md */
#include "sway_test.h"

static char	g_buf[TT_BUF];

int	main(void)
{
	static t_schemes	s;
	t_target_in			in;
	t_render			r;

	tt_pair(&s);
	in = tt_in(&s, TT_CONFIG);
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && tt_is(&r, &s.scheme[1]),
		"default: the dark side");
	in.pair_side = SIDE_LIGHT;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && tt_is(&r, &s.scheme[0]),
		"SIDE_LIGHT: the light side");
	in.pair_side = SIDE_DARK;
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(sway_render(&in, &r) == ERR_OK && tt_is(&r, &s.scheme[1]),
		"SIDE_DARK: the dark side");
	return (hw_done());
}
