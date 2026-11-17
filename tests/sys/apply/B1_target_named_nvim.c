/* B1 (and Publishes): apply_target_named knows "nvim", lower case only;
** the seven names give seven different targets; near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*names[] = {"tmux", "ghostty", "mako", "fuzzel",
		"yazi", "claude", "nvim"};
	static const char	*bad[] = {"", "NVIM", "Nvim", "nvi",
		"nvim ", " nvim", "nvims", "nvim\n", "nvim.lua", "neovim",
		"all", "nvim,tmux"};
	t_target			t[7];
	size_t				i;
	size_t				j;

	t[0] = TARGET_COUNT;
	HW_CHECK(apply_target_named("nvim", &t[0]), "\"nvim\" is not a target");
	HW_CHECK(t[0] == TARGET_NVIM, "\"nvim\" is not TARGET_NVIM");
	for (i = 0; i < 7; i++)
	{
		t[i] = TARGET_COUNT;
		HW_CHECK(apply_target_named(names[i], &t[i]), names[i]);
		HW_CHECK(t[i] < TARGET_COUNT, "a target is TARGET_COUNT or more");
		for (j = 0; j < i; j++)
			HW_CHECK(t[i] != t[j], "two names give the same target");
	}
	for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		HW_CHECK(!apply_target_named(bad[i], &t[0]), bad[i]);
	return (hw_done());
}
