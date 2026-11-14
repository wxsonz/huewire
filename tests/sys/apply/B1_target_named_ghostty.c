/* B1 (and Publishes): apply_target_named knows "ghostty", lower case
** only, as a target of its own; near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*bad[] = {"GHOSTTY", "Ghostty", "ghost", "ghostty ",
		" ghostty", "ghosttyy", "ghostty\n", "ghostty-dark", "gdbus"};
	t_target			t;
	t_target			u;
	size_t				i;

	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("ghostty", &t), "\"ghostty\" is not a target");
	HW_CHECK(t == TARGET_GHOSTTY, "\"ghostty\" is not TARGET_GHOSTTY");
	u = TARGET_COUNT;
	HW_CHECK(apply_target_named("tmux", &u) && u != t,
		"\"tmux\" and \"ghostty\" are not two targets");
	HW_CHECK(!apply_target_named("", &t),
		"\"\" is a target");
	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		HW_CHECK(!apply_target_named(bad[i], &t), bad[i]);
	return (hw_done());
}
