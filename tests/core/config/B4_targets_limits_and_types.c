/* B4: targets with a wrong type, a non-string element, over TARGETS_MAX
** names, a name of TARGET_NAME_LEN bytes or more, or set twice is
** ERR_BAD_INPUT with its line naming targets, and out holds defaults.
** core/config/CONTRACT.md */
#include "config_test.h"

static char	g_buf[2048];
static char	g_long[TARGET_NAME_LEN + 8];

static void	fill_char(char *dst, char ch, size_t n)
{
	memset(dst, ch, n);
	dst[n] = '\0';
}

int	main(void)
{
	int	i;

	hw_session_begin();
	/* wrong value type */
	CFG_BAD("targets = \"tmux\"\n", 1, "targets");
	CFG_BAD("targets = 'tmux'\n", 1, "targets");
	CFG_BAD("targets = 1\n", 1, "targets");
	CFG_BAD("targets = true\n", 1, "targets");
	CFG_BAD("targets = {}\n", 1, "targets");
	CFG_BAD("targets = { a = \"tmux\" }\n", 1, "targets");
	/* non-string element (line of the bad element) */
	CFG_BAD("targets = [1]\n", 1, "targets");
	CFG_BAD("targets = [\"tmux\", 2]\n", 1, "targets");
	CFG_BAD("targets = [\n  \"tmux\",\n  true,\n]\n", 3, "targets");
	CFG_BAD("targets = [[\"tmux\"]]\n", 1, "targets");
	CFG_BAD("targets = [{ a = \"tmux\" }]\n", 1, "targets");
	/* too many: TARGETS_MAX + 1, line of the extra element */
	strcpy(g_buf, "targets = [\n");
	for (i = 0; i < TARGETS_MAX + 1; i++)
	{
		snprintf(g_long, sizeof(g_long), "  \"t%d\",\n", i);
		strcat(g_buf, g_long);
	}
	strcat(g_buf, "]\n");
	CFG_BAD(g_buf, TARGETS_MAX + 2, "targets");
	/* too long: TARGET_NAME_LEN bytes and longer */
	fill_char(g_long, 'a', TARGET_NAME_LEN);
	snprintf(g_buf, sizeof(g_buf), "targets = [\"%s\"]\n", g_long);
	CFG_BAD(g_buf, 1, "targets");
	snprintf(g_buf, sizeof(g_buf), "targets = [\n  \"tmux\",\n  \"%s\",\n]\n",
		g_long);
	CFG_BAD(g_buf, 3, "targets");
	fill_char(g_long, 'b', TARGET_NAME_LEN + 4);
	snprintf(g_buf, sizeof(g_buf), "targets = [\"%s\"]\n", g_long);
	CFG_BAD(g_buf, 1, "targets");
	/* good targets before a later bad key are rolled back to defaults */
	CFG_BAD("targets = [\"tmux\"]\naccent = \"purple\"\n", 2, "accent");
	/* set twice */
	CFG_BAD("targets = [\"tmux\"]\n\"targets\" = []\n", 2, "targets");
	return (hw_done());
}
