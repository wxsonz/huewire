/* B3: when out is too small (any size short of what the files and the
** action need, and 0): ERR_NO_SPACE, out->err too, and no file is left
** open. */
#include "ghostty_test.h"

static char	g_buf[HWG_BUF];

static void	check_small(const t_target_in *in, const char *label)
{
	t_render	r;
	size_t		need;
	size_t		cap;
	t_err		e;
	int			bad;

	r = render_init(g_buf, sizeof(g_buf));
	e = ghostty_render(in, &r);
	if (e != ERR_OK)
	{
		fprintf(stderr, "%s: big buffer returned %d, want ERR_OK\n", label,
			(int)e);
		HW_CHECK(0, "B3: a big enough out renders");
		return ;
	}
	need = r.text.len;
	HW_CHECK(need > 0, "B3: rendering used the buffer");
	bad = 0;
	for (cap = 0; cap <= need && bad < 5; cap++)
	{
		memset(g_buf, 'x', sizeof(g_buf));
		r = render_init(g_buf, cap);
		e = ghostty_render(in, &r);
		if (e != ERR_NO_SPACE || r.err != ERR_NO_SPACE || r.open)
		{
			fprintf(stderr, "%s: cap %zu of %zu: returned %d, err %d, "
				"open %d; want ERR_NO_SPACE, closed\n", label, cap, need,
				(int)e, (int)r.err, (int)r.open);
			HW_CHECK(0, "B3: too small: ERR_NO_SPACE, no file open");
			bad++;
		}
		HW_CHECK(g_buf[cap] == 'x' || cap == sizeof(g_buf),
			"B3: nothing written past cap");
	}
}

int	main(void)
{
	t_scheme	a;
	t_scheme	b;
	t_schemes	ss;
	t_target_in	in;

	hwg_fake_scheme(&a, 5, false);
	hwg_fake_scheme(&b, 200, true);
	hwg_single(&ss, &a);
	hwg_in(&in, &ss, "/home/test/.config");
	check_small(&in, "B3 single");
	hwg_pair(&ss, &a, &b);
	check_small(&in, "B3 pair");
	return (hw_done());
}
