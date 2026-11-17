/* B4: when out is too small (0, every size up to 256, sizes across the
** whole render, around each file's start and end, and up to what the
** render needs): ERR_NO_SPACE, and no file is left open.
** core/nvim/CONTRACT.md */
#include "nvim_test.h"

#define NSTEPS 400

static char	g_small[NT_BUF];
static int	g_bad;

static void	try_cap(const t_target_in *in, size_t cap, size_t need)
{
	t_render	out;
	t_err		e;
	char		msg[160];

	if (cap > need || g_bad >= NT_MAX_FAILS)
		return ;
	out = render_init(g_small, cap);
	e = nvim_render(in, &out);
	if (e != ERR_NO_SPACE || out.err != ERR_NO_SPACE || out.open)
	{
		snprintf(msg, sizeof(msg), "cap %zu of %zu: %s, err %s, open %d",
			cap, need, nt_err(e), nt_err(out.err), out.open);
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
	static t_config		cfg;
	t_target_in			in;
	t_render			out;
	t_err				e;
	size_t				need;
	size_t				cap;
	uint32_t			k;
	int					tier1;

	hw_session_begin();
	nt_load_themes();
	if (!nt_pair(g_nt_theme[0], g_nt_theme[1], ACCENT_BLUE, &s))
		return (2);
	for (tier1 = 0; tier1 < 2; tier1++)
	{
		nt_config(&cfg, ACCENT_BLUE, tier1);
		in = nt_in(&s, &cfg);
		out = render_init(g_nt_buf, sizeof(g_nt_buf));
		e = nvim_render(&in, &out);
		if (e != ERR_OK || out.nfiles != 3)
		{
			fprintf(stderr, "the full render: %s, %u files; want ERR_OK, 3\n",
				nt_err(e), out.nfiles);
			HW_CHECK(0, "the full render works");
			return (hw_done());
		}
		need = out.text.len;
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
