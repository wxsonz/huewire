/* B1: nvim_tier1 is true by default: config_defaults, empty text, and a
** text that does not name it. core/config/CONTRACT.md */
#include "nvim_test.h"

int	main(void)
{
	t_config	c;

	hw_session_begin();
	memset(&c, 0xab, sizeof(c));
	config_defaults(&c);
	HW_CHECK(cfg_tier1_byte(&c) == 1, "config_defaults: nvim_tier1 true");
	memset(&c, 0, sizeof(c));
	config_defaults(&c);
	HW_CHECK(cfg_tier1_byte(&c) == 1,
		"config_defaults over zeros: nvim_tier1 true");
	HW_CHECK(cfg_ok("", &c, "empty text") && cfg_tier1_byte(&c) == 1,
		"empty text: nvim_tier1 true");
	HW_CHECK(cfg_ok("# only a comment\n", &c, "comment")
		&& cfg_tier1_byte(&c) == 1, "a comment: nvim_tier1 true");
	HW_CHECK(cfg_ok("accent = \"red\"\nkde_side = \"light\"\n", &c,
			"other keys") && cfg_tier1_byte(&c) == 1,
		"other known keys leave nvim_tier1 true");
	HW_CHECK(cfg_ok("nvim_tier = false\nnvim_tier1s = false\n"
			"Nvim_tier1 = false\n", &c, "near names")
		&& cfg_tier1_byte(&c) == 1, "near names do not set nvim_tier1");
	return (hw_done());
}
