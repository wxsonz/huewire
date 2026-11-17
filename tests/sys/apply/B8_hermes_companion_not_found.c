/* B8: hermes_light_theme names a theme that is not there (one dark
** scheme): ERR_NOT_FOUND, err is one line
** "hermes_light_theme '<name>' not found" (in it), nothing written, no
** "wrote" line, nothing recorded. Same for hermes_dark_theme with one
** light scheme. */
#include "hermes_test.h"

static void	one(const char *key, const char *name, t_schemes s)
{
	static const char *const	names[1] = {"alpha"};
	t_config					c;
	t_tlog						t;
	char						extra[300];
	char						want[300];

	snprintf(extra, sizeof(extra), "%s = \"%s\"\n", key, name);
	snprintf(want, sizeof(want), "%s '%s' not found", key, name);
	ah_config(&c, 1, names, extra);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_NOT_FOUND,
		"apply_run is not ERR_NOT_FOUND");
	HW_CHECK(strstr(t.log.err.data, want) != NULL,
		"err does not say `<key> '<name>' not found`");
	HW_CHECK(at_one_line(&t.log.err), "err is not one line");
	HW_CHECK(strstr(t.log.out.data, "wrote ") == NULL, "out says a file "
		"was written");
	HW_CHECK(ah_none_written(&c), "a skin was written");
	HW_CHECK(!at_exists(getenv("HUEWIRE_RECORD")), "an action was recorded");
}

int	main(void)
{
	t_schemes	light;

	hw_session_begin();
	one("hermes_light_theme", "No Such Theme", at_single(8));
	light = at_single(9);
	light.side[0] = SIDE_LIGHT;
	light.scheme[0].is_dark = false;
	one("hermes_dark_theme", "Nor This One", light);
	return (hw_done());
}
