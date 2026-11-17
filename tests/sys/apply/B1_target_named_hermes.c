/* B1 (names): apply_target_named("hermes") is TARGET_HERMES; the name is
** lower case only. */
#include "hermes_test.h"

int	main(void)
{
	t_target	t;

	hw_session_begin();
	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("hermes", &t), "\"hermes\" is not a target");
	HW_CHECK(t == TARGET_HERMES, "\"hermes\" is not TARGET_HERMES");
	t = TARGET_COUNT;
	HW_CHECK(!apply_target_named("Hermes", &t), "\"Hermes\" is a target");
	HW_CHECK(t == TARGET_COUNT, "out changed on a name that is not a target");
	return (hw_done());
}
