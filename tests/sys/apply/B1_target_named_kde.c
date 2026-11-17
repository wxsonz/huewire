/* B1 (names): apply_target_named("kde") is TARGET_KDE; lower case only. */
#include "kde_test.h"

int	main(void)
{
	t_target	t;

	hw_session_begin();
	t = TARGET_COUNT;
	HW_CHECK(apply_target_named("kde", &t), "\"kde\" is not a target");
	HW_CHECK(t == TARGET_KDE, "\"kde\" is not TARGET_KDE");
	t = TARGET_COUNT;
	HW_CHECK(!apply_target_named("KDE", &t), "\"KDE\" is a target");
	HW_CHECK(t == TARGET_COUNT, "out changed on a name that is not a target");
	return (hw_done());
}
