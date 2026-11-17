/* B6: skin[0]'s empty skin becomes the first `skin: <name>` line of
** <home>/config.yaml (indented or not). sys/config/CONTRACT.md */
#include "hermes_test.h"

/* skin[0]'s home is $HOME/h<n>, set in config.toml; its skin is empty */
static void	yaml_case(const char *what, const char *yaml, const char *want)
{
	static int	n;
	t_config	c;
	char		sub[32];
	char		home[PATH_MAX_LEN];
	char		text[PATH_MAX_LEN + 64];

	snprintf(sub, sizeof(sub), "h%d", n++);
	ct_home(home, sizeof(home), sub);
	hm_yaml(sub, yaml);
	snprintf(text, sizeof(text), "hermes_home = \"%s\"\n", home);
	ct_write_config_str(text);
	HW_CHECK(hm_load(what, &c) == ERR_OK, "config.yaml case: ERR_OK");
	hm_check_count(&c, 1, what);
	hm_check_skin(&c, 0, home, want, what);
}

int	main(void)
{
	hw_session_begin();
	yaml_case("unindented", "skin: forest\n", "forest");
	yaml_case("indented by spaces", "display:\n  skin: ocean\n", "ocean");
	yaml_case("indented by a tab", "display:\n\tskin: tabbed\n", "tabbed");
	yaml_case("first of two", "a: 1\nskin: first\nskin: second\n", "first");
	yaml_case("after other keys", "model: x\nname: y\n  skin: deep\n",
		"deep");
	yaml_case("name chars", "skin: Dark_mode-2\n", "Dark_mode-2");
	yaml_case("name ends at the first other char", "skin: one two\n", "one");
	yaml_case("no newline at the end", "skin: last", "last");
	yaml_case("extra spaces after the colon", "skin:    spaced\n", "spaced");
	/* a key that merely ends in skin: is not the line */
	yaml_case("display_skin is not skin", "display_skin: no\nskin: yes\n",
		"yes");
	/* a quoted value has no [A-Za-z0-9_-] right after the colon */
	yaml_case("a quoted value is skipped", "skin: \"q\"\nskin: plain\n",
		"plain");
	return (hw_done());
}
