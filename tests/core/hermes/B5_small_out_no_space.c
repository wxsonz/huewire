/* B5: when out is too small (0, every size up to 256, sizes across the
** whole render, around each file's start and end, and up to what the
** render needs): ERR_NO_SPACE, and no file is left open.
** core/hermes/CONTRACT.md */
#include "hermes_test.h"

#define NSTEPS 400

static char	g_small[HT_BUF];
static int	g_bad;

static void	try_cap(const t_target_in *in, size_t cap, size_t need)
{
	t_render	out;
	t_err		e;
	char		msg[160];

	if (cap >= need || g_bad >= HT_MAX_FAILS)
		return ;
	out = render_init(g_small, cap);
	e = hermes_render(in, &out);
	if (e != ERR_NO_SPACE || out.err != ERR_NO_SPACE || out.open)
	{
		snprintf(msg, sizeof(msg), "cap %zu of %zu: %s, err %s, open %d",
			cap, need, ht_err(e), ht_err(out.err), out.open);
		HW_CHECK(0, msg);
		g_bad++;
	}
}

static void	around(const t_target_in *in, size_t at, size_t need)
{
	size_t	d;

	for (d = 0; d <= 6; d++)
	{
		if (at >= d)
			try_cap(in, at - d, need);
		try_cap(in, at + d, need);
	}
}

int	main(void)
{
	static t_schemes	s;
	static t_schemes	p;
	static t_config		cfg;
	const t_schemes		*which[2];
	const char			*prev[HERMES_SKINS_MAX];
	t_target_in			in;
	t_render			out;
	t_err				e;
	size_t				need;
	size_t				cap;
	uint32_t			k;
	int					w;

	hw_session_begin();
	ht_load_themes();
	if (!ht_single(g_ht_theme[0], ACCENT_BLUE, &s)
		|| !ht_pair(g_ht_theme[0], g_ht_theme[1 % g_ht_nthemes], ACCENT_BLUE,
			&p)
		|| !ht_config(&cfg, ACCENT_BLUE, g_ht_b1, 4, prev))
		return (2);
	which[0] = &s;
	which[1] = &p;
	for (w = 0; w < 2; w++)
	{
		in = ht_in(which[w], &cfg, prev, NULL);
		out = render_init(g_ht_buf, sizeof(g_ht_buf));
		e = hermes_render(&in, &out);
		if (e != ERR_OK || out.nfiles != 4)
		{
			fprintf(stderr, "the full render: %s, %u files; want ERR_OK, 4\n",
				ht_err(e), out.nfiles);
			HW_CHECK(0, "the full render works");
			return (hw_done());
		}
		need = out.text.len + 1;
		for (cap = 0; cap <= 256; cap++)
			try_cap(&in, cap, need);
		for (cap = 0; cap < NSTEPS; cap++)
			try_cap(&in, need * cap / NSTEPS, need);
		for (k = 0; k < out.nfiles; k++)
		{
			around(&in, out.file[k].path, need);
			around(&in, out.file[k].data, need);
			around(&in, out.file[k].data + out.file[k].len, need);
		}
		around(&in, need, need);
	}
	return (hw_done());
}
