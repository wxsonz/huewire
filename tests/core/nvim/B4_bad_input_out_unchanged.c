/* B4: a NULL schemes or cfg, a count other than 1 or 2, a NULL
** dir[BASE_CONFIG] or dir[BASE_CACHE], or a path too long for PATH_MAX_LEN:
** ERR_BAD_INPUT, out unchanged. A path of PATH_MAX_LEN - 1 still fits.
** core/nvim/CONTRACT.md */
#include "nvim_test.h"

#define SNAP (1 << 20)

static char	g_snap_buf[SNAP];
static char	g_long[PATH_MAX_LEN + 64];

static void	bad(const t_target_in *in, const char *what)
{
	t_render	out;
	t_render	snap;
	t_err		e;
	char		msg[256];

	memset(g_nt_buf, 'x', SNAP);
	out = render_init(g_nt_buf, SNAP);
	memcpy(&snap, &out, sizeof(out));
	memcpy(g_snap_buf, g_nt_buf, SNAP);
	e = nvim_render(in, &out);
	snprintf(msg, sizeof(msg), "%s: returns %s, want ERR_BAD_INPUT", what,
		nt_err(e));
	HW_CHECK(e == ERR_BAD_INPUT, msg);
	snprintf(msg, sizeof(msg), "%s: out changed", what);
	HW_CHECK(memcmp(&snap, &out, sizeof(out)) == 0, msg);
	HW_CHECK(memcmp(g_snap_buf, g_nt_buf, SNAP) == 0, msg);
}

static void	fits(const t_target_in *in, const char *what)
{
	t_render	out;
	t_err		e;
	char		msg[256];

	out = render_init(g_nt_buf, sizeof(g_nt_buf));
	e = nvim_render(in, &out);
	snprintf(msg, sizeof(msg), "%s fits: %s, %u files; want ERR_OK, 3", what,
		nt_err(e), out.nfiles);
	HW_CHECK(e == ERR_OK && out.nfiles == 3, msg);
}

/* g_long as an absolute folder whose path + tail is len characters */
static const char	*long_dir(size_t len, const char *tail)
{
	size_t	n;

	n = len - strlen(tail);
	memset(g_long, 0, sizeof(g_long));
	g_long[0] = '/';
	memset(g_long + 1, 'd', n - 1);
	return (g_long);
}

int	main(void)
{
	static t_schemes	s;
	static t_schemes	s2;
	static t_config		cfg;
	t_target_in			in;
	uint32_t			counts[3] = {0, 3, 0xffffffffu};
	int					i;
	char				msg[128];

	hw_session_begin();
	nt_load_themes();
	if (!nt_single(g_nt_theme[0], ACCENT_BLUE, &s))
		return (2);
	nt_config(&cfg, ACCENT_BLUE, true);
	in = nt_in(NULL, &cfg);
	bad(&in, "NULL schemes");
	in = nt_in(&s, NULL);
	bad(&in, "NULL cfg");
	for (i = 0; i < 3; i++)
	{
		s2 = s;
		s2.count = counts[i];
		in = nt_in(&s2, &cfg);
		snprintf(msg, sizeof(msg), "count %u", counts[i]);
		bad(&in, msg);
	}
	in = nt_in(&s, &cfg);
	in.dir[BASE_CONFIG] = NULL;
	bad(&in, "NULL dir[BASE_CONFIG]");
	in = nt_in(&s, &cfg);
	in.dir[BASE_CACHE] = NULL;
	bad(&in, "NULL dir[BASE_CACHE]");
	in = nt_in(&s, &cfg);
	in.dir[BASE_CONFIG] = long_dir(PATH_MAX_LEN, NT_PALETTE);
	bad(&in, "a palette path of PATH_MAX_LEN characters");
	in.dir[BASE_CONFIG] = long_dir(PATH_MAX_LEN + 40, NT_PALETTE);
	bad(&in, "a config dir longer than PATH_MAX_LEN");
	in.dir[BASE_CONFIG] = long_dir(PATH_MAX_LEN - 1, NT_PALETTE);
	fits(&in, "a palette path of PATH_MAX_LEN - 1 characters");
	in = nt_in(&s, &cfg);
	in.dir[BASE_CACHE] = long_dir(PATH_MAX_LEN, NT_STAMP);
	bad(&in, "a stamp path of PATH_MAX_LEN characters");
	in.dir[BASE_CACHE] = long_dir(PATH_MAX_LEN - 1, NT_STAMP);
	fits(&in, "a stamp path of PATH_MAX_LEN - 1 characters");
	return (hw_done());
}
