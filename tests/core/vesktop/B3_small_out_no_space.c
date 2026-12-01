/* B3: out too small (its buffer or its file slots): ERR_NO_SPACE, no
** file left open. core/vesktop/CONTRACT.md */
#include "vesktop_test.h"

static char	g_buf[TT_BUF];

static void	every_cap(const t_target_in *in, const char *what)
{
	t_render	r;
	size_t		n;
	int			bad;

	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(vesktop_render(in, &r) == ERR_OK, "a big buffer: ERR_OK");
	n = r.text.len;
	bad = 0;
	for (size_t cap = 0; cap < n; cap += (cap < 512 ? 1 : 97))
	{
		r = render_init(g_buf, cap);
		if (vesktop_render(in, &r) != ERR_NO_SPACE || r.err != ERR_NO_SPACE
			|| r.open)
			bad++;
	}
	HW_CHECK(bad == 0, what);
}

int	main(void)
{
	static t_schemes	one;
	static t_schemes	two;
	t_target_in			in;
	t_render			r;

	tt_single(&one, TT_DARK);
	tt_pair(&two);
	in = tt_in(&one, TT_CONFIG);
	every_cap(&in, "single: every buffer too small");
	in = tt_in(&two, TT_CONFIG);
	every_cap(&in, "pair: every buffer too small");
	r = render_init(g_buf, sizeof(g_buf));
	while (r.nfiles < RENDER_FILES_MAX)
	{
		render_file_begin(&r, "/f");
		render_file_end(&r);
	}
	HW_CHECK(vesktop_render(&in, &r) == ERR_NO_SPACE && !r.open,
		"no file slot left: ERR_NO_SPACE, nothing open");
	return (hw_done());
}
