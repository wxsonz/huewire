/* B2: the files come in the contract's order (single: huewire.conf; pair:
** huewire-light, huewire-dark, huewire.conf), then exactly one action:
** gdbus ... reload-config [] {}, argument for argument. */
#include "ghostty_test.h"

static char	g_buf[HWG_BUF];

static void	check_action(const t_render *r, const char *label)
{
	const char	*arg;
	uint32_t	k;

	if (r->nactions != 1)
	{
		fprintf(stderr, "%s: nactions %u, want 1\n", label, r->nactions);
		HW_CHECK(0, "B2: exactly one action");
		return ;
	}
	if (r->action[0].argc != HWG_ACTION_ARGC)
	{
		fprintf(stderr, "%s: argc %u, want %zu\n", label,
			r->action[0].argc, HWG_ACTION_ARGC);
		HW_CHECK(0, "B2: the action has exactly the listed arguments");
	}
	for (k = 0; k < HWG_ACTION_ARGC; k++)
	{
		arg = render_arg(r, 0, k);
		if (arg == NULL || strcmp(arg, g_hwg_action[k]) != 0)
		{
			fprintf(stderr, "%s: arg %u: got '%s', want '%s'\n", label, k,
				arg ? arg : "(null)", g_hwg_action[k]);
			HW_CHECK(0, "B2: action argument");
		}
	}
	HW_CHECK(render_arg(r, 0, (uint32_t)HWG_ACTION_ARGC) == NULL,
		"B2: no argument after the listed ones");
}

static void	check_paths(const t_render *r, const char *config,
	const char *const *names, uint32_t n, const char *label)
{
	char		want[PATH_MAX_LEN];
	const char	*got;
	uint32_t	i;

	if (r->nfiles != n)
	{
		fprintf(stderr, "%s: nfiles %u, want %u\n", label, r->nfiles, n);
		HW_CHECK(0, "B2: file count");
	}
	for (i = 0; i < n; i++)
	{
		hwg_path(want, sizeof(want), config, names[i]);
		got = render_path(r, i);
		if (got == NULL || strcmp(got, want) != 0)
		{
			fprintf(stderr, "%s: file %u: got '%s', want '%s'\n", label, i,
				got ? got : "(null)", want);
			HW_CHECK(0, "B2: file order");
		}
	}
}

int	main(void)
{
	static const char *const	single[] = {"huewire.conf"};
	static const char *const	pair[] = {"huewire-light", "huewire-dark",
		"huewire.conf"};
	t_scheme					a;
	t_scheme					b;
	t_schemes					ss;
	t_target_in					in;
	t_render					r;
	const char					*config;

	hw_session_begin();
	config = getenv("XDG_CONFIG_HOME");
	hwg_fake_scheme(&a, 11, false);
	hwg_fake_scheme(&b, 99, true);
	hwg_single(&ss, &a);
	hwg_in(&in, &ss, config);
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(ghostty_render(&in, &r) == ERR_OK, "B2 single: ERR_OK");
	check_paths(&r, config, single, 1, "B2 single");
	check_action(&r, "B2 single");
	hwg_pair(&ss, &a, &b);
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(ghostty_render(&in, &r) == ERR_OK, "B2 pair: ERR_OK");
	check_paths(&r, config, pair, 3, "B2 pair");
	check_action(&r, "B2 pair");
	return (hw_done());
}
