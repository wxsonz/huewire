/* B1 (names): apply_target_named("spicetify") is TARGET_SPICETIFY; the name
** is lower case only. */
#include "spicetify_test.h"

int	main(void)
{
	t_target	t;

	hw_session_begin();
	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("spicetify", &t),
		"\"spicetify\" is not a target");
	HW_CHECK(t == TARGET_SPICETIFY, "\"spicetify\" is not TARGET_SPICETIFY");
	t = TARGET_COUNT;
	HW_CHECK(!apply_target_named("Spicetify", &t),
		"\"Spicetify\" is a target");
	HW_CHECK(t == TARGET_COUNT, "out changed on a name that is not a target");
	return (hw_done());
}
