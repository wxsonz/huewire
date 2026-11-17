/* B1: the defaults hold one empty hermes skin (skin[0]) and no
** hermes_*_theme, from config_defaults and from a text that sets no
** hermes key. core/config/CONTRACT.md */
#include "hermes_test.h"

int	main(void)
{
	t_config	c;

	hw_session_begin();
	memset(&c, 0xab, sizeof(c));
	config_defaults(&c);
	HW_CHECK(cfg_hermes_is_defaults(&c),
		"config_defaults: one empty skin, no hermes themes");
	HW_CHECK(cfg_ok("", &c, "empty text") && cfg_hermes_is_defaults(&c),
		"empty text: one empty skin, no hermes themes");
	HW_CHECK(cfg_ok("accent = \"red\"\nhermes_theme = 'auto'\n", &c,
			"no hermes key") && cfg_hermes_is_defaults(&c),
		"keys that are not hermes's leave the skins as the defaults");
	HW_CHECK(cfg_ok("[table]\nhermes_home = \"~/h\"\nhermes_skin = \"s\"\n",
			&c, "under [table]") && cfg_hermes_is_defaults(&c),
		"hermes keys under another table are ignored");
	return (hw_done());
}
