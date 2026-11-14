/* B1 (and Publishes): apply_target_named knows "tmux", lower case only;
** near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*bad[] = {"", "TMUX", "Tmux", "tmu", "tmux ",
		" tmux", "tmuxx", "tmux\n", "tmux,ghostty", "all"};
	t_target			t;
	size_t				i;

	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("tmux", &t), "\"tmux\" is not a target");
	HW_CHECK(t == TARGET_TMUX, "\"tmux\" is not TARGET_TMUX");
	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		HW_CHECK(!apply_target_named(bad[i], &t), bad[i]);
	return (hw_done());
}
