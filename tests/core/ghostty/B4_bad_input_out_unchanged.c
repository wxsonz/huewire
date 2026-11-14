/* B4: NULL schemes, a count other than 1 or 2, a NULL dir[BASE_CONFIG],
** a config dir holding ',', or one too long for PATH_MAX_LEN:
** ERR_BAD_INPUT, and out (struct and buffer) unchanged. */
#include "ghostty_test.h"

static char	g_buf[HWG_BUF];
static char	g_before[HWG_BUF];

static void	check_bad(const t_target_in *in, const char *label)
{
	t_render	r;
	t_render	before;
	t_err		e;

	memset(g_buf, 'q', sizeof(g_buf));
	r = render_init(g_buf, sizeof(g_buf));
	memcpy(&before, &r, sizeof(r));
	memcpy(g_before, g_buf, sizeof(g_buf));
	e = ghostty_render(in, &r);
	if (e != ERR_BAD_INPUT)
	{
		fprintf(stderr, "%s: returned %d, want ERR_BAD_INPUT (%d)\n", label,
			(int)e, (int)ERR_BAD_INPUT);
		HW_CHECK(0, label);
	}
	if (memcmp(&before, &r, sizeof(r)) != 0)
	{
		fprintf(stderr, "%s: out struct changed\n", label);
		HW_CHECK(0, label);
	}
	if (memcmp(g_before, g_buf, sizeof(g_buf)) != 0)
	{
		fprintf(stderr, "%s: out buffer changed\n", label);
		HW_CHECK(0, label);
	}
}

static void	check_counts(t_schemes *ss, const t_target_in *in)
{
	static const uint32_t	counts[] = {0, 3, 4, 255, UINT32_MAX};
	char					label[64];
	uint32_t				keep;
	size_t					i;

	keep = ss->count;
	for (i = 0; i < sizeof(counts) / sizeof(counts[0]); i++)
	{
		ss->count = counts[i];
		snprintf(label, sizeof(label), "B4 count %u", counts[i]);
		check_bad(in, label);
	}
	ss->count = keep;
}

int	main(void)
{
	static char	longdir[PATH_MAX_LEN + 1];
	t_scheme	a;
	t_scheme	b;
	t_schemes	ss;
	t_target_in	in;
	t_render	r;

	hwg_fake_scheme(&a, 42, false);
	hwg_fake_scheme(&b, 43, true);
	/* control: valid input is not refused */
	hwg_single(&ss, &a);
	hwg_in(&in, &ss, "/home/test/.config");
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(ghostty_render(&in, &r) == ERR_OK,
		"B4 control: a valid single renders (ERR_OK)");
	hwg_pair(&ss, &a, &b);
	r = render_init(g_buf, sizeof(g_buf));
	HW_CHECK(ghostty_render(&in, &r) == ERR_OK,
		"B4 control: a valid pair renders (ERR_OK)");
	/* NULL schemes */
	in.schemes = NULL;
	check_bad(&in, "B4 NULL schemes");
	in.schemes = &ss;
	/* count other than 1 or 2 */
	check_counts(&ss, &in);
	/* NULL config dir, single and pair */
	in.dir[BASE_CONFIG] = NULL;
	check_bad(&in, "B4 NULL dir[BASE_CONFIG], pair");
	hwg_single(&ss, &a);
	check_bad(&in, "B4 NULL dir[BASE_CONFIG], single");
	/* a ',' in the config dir */
	in.dir[BASE_CONFIG] = "/home/te,st/.config";
	check_bad(&in, "B4 ',' in config dir, single");
	hwg_pair(&ss, &a, &b);
	check_bad(&in, "B4 ',' in config dir, pair");
	in.dir[BASE_CONFIG] = "/home/test/.config,";
	check_bad(&in, "B4 trailing ',' in config dir, pair");
	/* a config dir too long for PATH_MAX_LEN */
	memset(longdir, 'a', PATH_MAX_LEN);
	longdir[0] = '/';
	longdir[PATH_MAX_LEN] = '\0';
	in.dir[BASE_CONFIG] = longdir;
	check_bad(&in, "B4 config dir of PATH_MAX_LEN chars, pair");
	hwg_single(&ss, &a);
	check_bad(&in, "B4 config dir of PATH_MAX_LEN chars, single");
	return (hw_done());
}
