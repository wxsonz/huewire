/* B1 (and Publishes): apply_target_named knows "fuzzel", lower case only;
** the four names give four different targets; near misses are false. */
#include "apply_test.h"

int	main(void)
{
	static const char	*names[] = {"tmux", "ghostty", "mako", "fuzzel"};
	static const char	*bad[] = {"", "FUZZEL", "Fuzzel", "fuzze",
		"fuzzel ", " fuzzel", "fuzzell", "fuzzel\n", "fuzzel.ini", "all"};
	t_target			t[4];
	size_t				i;
	size_t				j;

	t[3] = TARGET_COUNT;
	HW_CHECK(apply_target_named("fuzzel", &t[3]), "\"fuzzel\" is not a target");
	HW_CHECK(t[3] == TARGET_FUZZEL, "\"fuzzel\" is not TARGET_FUZZEL");
	for (i = 0; i < 4; i++)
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
