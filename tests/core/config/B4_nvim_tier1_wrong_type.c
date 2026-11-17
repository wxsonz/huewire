/* B4: nvim_tier1 with a string, an integer, an array or a table value, or
** set twice, is ERR_BAD_INPUT naming nvim_tier1, and out holds the
** defaults (nvim_tier1 true). core/config/CONTRACT.md */
#include "nvim_test.h"

static void	bad(const char *s, int line, const char *needle,
			const char *file, int at)
{
	t_config	c;

	cfg_bad_at(s, line, needle, s, file, at);
	cfg_parse(s, &c);
	if (cfg_tier1_byte(&c) != 1)
	{
		fprintf(stderr, "%s:%d: %s: nvim_tier1 is %d, want the default 1\n",
			file, at, s, cfg_tier1_byte(&c));
		g_hw_failed++;
	}
}

#define BAD(s, line) bad((s), (line), "nvim_tier1", __FILE__, __LINE__)

int	main(void)
{
	hw_session_begin();
	BAD("nvim_tier1 = \"false\"\n", 1);
	BAD("nvim_tier1 = \"true\"\n", 1);
	BAD("nvim_tier1 = 'false'\n", 1);
	BAD("nvim_tier1 = \"\"\n", 1);
	BAD("nvim_tier1 = 0\n", 1);
	BAD("nvim_tier1 = 1\n", 1);
	BAD("nvim_tier1 = [true]\n", 1);
	BAD("nvim_tier1 = []\n", 1);
	BAD("nvim_tier1 = { on = true }\n", 1);
	BAD("nvim_tier1 = {}\n", 1);
	BAD("accent = \"red\"\n# c\nnvim_tier1 = 1\n", 3);
	/* a false before the bad key is dropped with the rest */
	bad("nvim_tier1 = false\naccent = 5\n", 2, "accent", __FILE__, __LINE__);
	/* set twice */
	BAD("nvim_tier1 = false\nnvim_tier1 = false\n", 2);
	BAD("nvim_tier1 = true\n\"nvim_tier1\" = false\n", 2);
	return (hw_done());
}
