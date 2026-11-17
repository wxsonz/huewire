/* B1: targets defaults to ghostty, tmux, yazi, nvim in that order:
** config_defaults, empty text, and text that does not set targets.
** core/config/CONTRACT.md */
#include "config_test.h"

static int	defaults_ok(const t_config *c)
{
	return (c->ntargets == 4
		&& strcmp(c->target[0], "ghostty") == 0
		&& strcmp(c->target[1], "tmux") == 0
		&& strcmp(c->target[2], "yazi") == 0
		&& strcmp(c->target[3], "nvim") == 0);
}

int	main(void)
{
	t_config	c;

	hw_session_begin();
	memset(&c, 0xab, sizeof(c));
	config_defaults(&c);
	HW_CHECK(defaults_ok(&c), "config_defaults over junk: 4 default targets");
	memset(&c, 0, sizeof(c));
	config_defaults(&c);
	HW_CHECK(defaults_ok(&c), "config_defaults over zeros: same");
	HW_CHECK(cfg_ok("", &c, "empty text") && defaults_ok(&c),
		"empty text: 4 default targets");
	HW_CHECK(cfg_ok("# only a comment\n", &c, "comment") && defaults_ok(&c),
		"comment only: 4 default targets");
	HW_CHECK(cfg_ok("accent = \"red\"\nhermes_keep = [\"banner\"]\n", &c,
			"other keys") && defaults_ok(&c),
		"other known keys leave targets at the defaults");
	HW_CHECK(cfg_ok("target = [\"mako\"]\nTargets = [\"mako\"]\n"
			"targets_extra = [\"mako\"]\n", &c, "near names")
		&& defaults_ok(&c), "near names do not change targets");
	HW_CHECK(cfg_ok("[table]\ntargets = [\"mako\"]\n", &c, "[table]")
		&& defaults_ok(&c), "under [table] targets is ignored");
	return (hw_done());
}
