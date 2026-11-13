/* tests/smoke/session.c: hwtest.h's session points HOME and XDG_* into a
** temporary folder (DESK-8). Manager's file. */
#include "hwtest.h"

int	main(void)
{
	const char	*home;

	hw_session_begin();
	home = getenv("HOME");
	HW_CHECK(home != NULL && strstr(home, "/hwtest.") != NULL,
		"HOME is in the session");
	HW_CHECK(strcmp(getenv("XDG_DATA_DIRS"), "/usr/share") == 0,
		"XDG_DATA_DIRS");
	HW_CHECK(getenv("DBUS_SESSION_BUS_ADDRESS") == NULL, "no D-Bus");
	return (hw_done());
}
