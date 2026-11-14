/* B1 (and Publishes): apply_target_named knows "yazi", lower case only;
** the six names give six different targets; near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*names[] = {"tmux", "ghostty", "mako", "fuzzel",
		"yazi", "claude"};
	static const char	*bad[] = {"", "YAZI", "Yazi", "yaz",
		"yazi ", " yazi", "yazis", "yazi\n", "yazi.json", "all", "yazi,tmux"};
	t_target			t[6];
	size_t				i;
	size_t				j;

	t[0] = TARGET_COUNT;
	HW_CHECK(apply_target_named("yazi", &t[0]), "\"yazi\" is not a target");
	HW_CHECK(t[0] == TARGET_YAZI, "\"yazi\" is not TARGET_YAZI");
	for (i = 0; i < 6; i++)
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
