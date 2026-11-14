/* B1: every form of the subset parses (unknown keys), and the known keys
** around them still take effect. core/config/CONTRACT.md */
#include "config_test.h"

static const char	*g_forms[] = {
	"# only a comment\n",
	"   # indented comment\n\n\n",
	"x = 1\n",
	"x=1",
	"\tx\t=\t1\t\n",
	"bare-key_09AZ = 1\n",
	"\"quoted key\" = 1\n",
	"s = \"basic\"\n",
	"s = \"\"\n",
	"s = 'literal'\n",
	"s = ''\n",
	"s = 'no \\escapes \\q here'\n",
	"s = \"a#b\" # not a comment inside the string\n",
	"b = true\nc = false\n",
	"n = 0\nm = 42\nk = -7\n",
	"a = []\n",
	"a = [1, 2, 3]\n",
	"a = [1, 2, 3,]\n",
	"a = [\"x\", 'y']\n",
	"a = [[1, 2], [3]]\n",
	"a = [\n  1,\n  2,\n]\n",
	"a = [\n  \"x\", # first\n  # a whole comment line\n  \"y\",\n]\n",
	"a = [ { k = 1 }, { k = 2 } ]\n",
	"t = {}\n",
	"t = { a = 1, b = \"x\", c = true, d = [1, 2], e = { f = 'g' } }\n",
	"t = { \"q k\" = 1 }\n",
	"[table]\nx = 1\n",
	"[table] # comment after a header\nx = 1\n",
	"[ table ]\n",
	"[one]\nx = 1\n[two]\nx = 1\n",
	"x = 1\n[t]\nx = 1\n",
	"[[aot]]\nx = 1\n[[aot]]\nx = 2\n",
	"[[aot]] # comment\nkeep = [\n  'a',\n  'b',\n]\n",
	"x = 1 # comment after a value\n",
};

static int	has_header(const char *s)
{
	return (s[0] == '[' || strstr(s, "\n[") != NULL);
}

int	main(void)
{
	t_config	c;
	size_t		i;
	char		buf[1024];

	hw_session_begin();
	for (i = 0; i < sizeof(g_forms) / sizeof(*g_forms); i++)
	{
		if (!cfg_ok(g_forms[i], &c, g_forms[i]))
			g_hw_failed++;
		else if (!cfg_is_defaults(&c))
		{
			fprintf(stderr, "%s: unknown keys changed the defaults\n",
				g_forms[i]);
			g_hw_failed++;
		}
		/* the same form after a known key, and before one when the form
		** opens no table */
		snprintf(buf, sizeof(buf), "accent = \"red\"\n%s\n%s", g_forms[i],
			has_header(g_forms[i]) ? "" : "kde_side = \"light\"\n");
		if (!cfg_ok(buf, &c, buf))
			g_hw_failed++;
		else
			HW_CHECK(c.accent == ACCENT_RED && (has_header(g_forms[i])
				|| c.kde_side == SIDE_LIGHT),
				"known keys around a form take effect");
	}
	HW_CHECK(cfg_ok("accent='green' # literal\n", &c, "literal value")
		&& c.accent == ACCENT_GREEN, "a literal string value");
	HW_CHECK(cfg_ok("\"accent\" = \"cyan\"\n", &c, "quoted key")
		&& c.accent == ACCENT_CYAN, "a quoted key is the same key");
	HW_CHECK(cfg_ok("accent=\"yellow\"", &c, "no spaces, no newline")
		&& c.accent == ACCENT_YELLOW, "no spaces and no final newline");
	return (hw_done());
}
