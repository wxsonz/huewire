/* B5: text_putf(t, "%s=%d", "a", 3) appends a=3. core/text/CONTRACT.md */
#include "text_test.h"

int	main(void)
{
	char	buf[32];
	t_text	t;

	hw_session_begin();
	t = tt_open(buf, sizeof(buf));
	text_putf(&t, "%s=%d", "a", 3);
	HW_CHECK(tt_is(&t, "a=3", "putf"), "B5 putf gives a=3");
	text_putf(&t, "%s=%d", "a", 3);
	HW_CHECK(tt_is(&t, "a=3a=3", "putf twice"), "B5 putf appends");
	text_putf(&t, " %x %05.1f %%", 255, 2.5);
	HW_CHECK(tt_is(&t, "a=3a=3 ff 002.5 %", "putf more"),
		"B5 putf follows vsnprintf");
	HW_CHECK(!t.full, "B5 putf that fits is not full");
	return (hw_done());
}
