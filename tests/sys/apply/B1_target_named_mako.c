/* B1 (and Publishes): apply_target_named knows "mako", lower case only,
** as a target of its own; near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*bad[] = {"", "MAKO", "Mako", "mak", "mako ",
		" mako", "makoo", "mako\n", "makoctl", "mako,tmux"};
	t_target			t;
	t_target			u;
	size_t				i;

	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("mako", &t), "\"mako\" is not a target");
	HW_CHECK(t == TARGET_MAKO, "\"mako\" is not TARGET_MAKO");
	u = TARGET_COUNT;
	HW_CHECK(apply_target_named("ghostty", &u) && u != t,
		"\"ghostty\" and \"mako\" are not two targets");
	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		HW_CHECK(!apply_target_named(bad[i], &t), bad[i]);
	return (hw_done());
}
