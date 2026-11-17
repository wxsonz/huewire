/* B1: an expr or match holding a newline is ERR_BAD_INPUT and nothing is
** recorded. sys/devtools/CONTRACT.md */
#include "devtools_test.h"

int	main(void)
{
	uint32_t	ok;
	char		got[256];

	hw_session_begin();
	ok = 99;
	HW_CHECK(devtools_evaluate(9223, "xpui", "a\nb", &ok) == ERR_BAD_INPUT,
		"newline in expr: want ERR_BAD_INPUT");
	HW_CHECK(ok == 0, "newline in expr: ok_pages is not 0");
	HW_CHECK(devtools_evaluate(9223, "x\npui", "a", &ok) == ERR_BAD_INPUT,
		"newline in match: want ERR_BAD_INPUT");
	ft_slurp(getenv("HUEWIRE_RECORD"), got, sizeof(got));
	HW_CHECK(got[0] == '\0', "something was recorded");
	HW_CHECK(access(getenv("HUEWIRE_RECORD"), F_OK) != 0,
		"the record file was made");
	HW_CHECK(devtools_evaluate(9223, "xpui", "a", &ok) == ERR_OK,
		"a good call after the bad ones: want ERR_OK");
	ft_slurp(getenv("HUEWIRE_RECORD"), got, sizeof(got));
	HW_CHECK(strcmp(got, "devtools 127.0.0.1:9223 xpui a\n") == 0,
		"the good call is not the only line");
	return (hw_done());
}
