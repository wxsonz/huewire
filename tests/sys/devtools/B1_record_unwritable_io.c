/* B1: a record file that can't be appended to is ERR_IO.
** sys/devtools/CONTRACT.md */
#include "devtools_test.h"

int	main(void)
{
	uint32_t	ok;
	char		path[700];

	hw_session_begin();
	ok = 99;
	setenv("HUEWIRE_RECORD", g_hw_session, 1);
	HW_CHECK(devtools_evaluate(9223, "xpui", "a", &ok) == ERR_IO,
		"the record is a folder: want ERR_IO");
	snprintf(path, sizeof(path), "%s/no/such/dir/record", g_hw_session);
	setenv("HUEWIRE_RECORD", path, 1);
	HW_CHECK(devtools_evaluate(9223, "xpui", "a", &ok) == ERR_IO,
		"the record's folder is missing: want ERR_IO");
	return (hw_done());
}
