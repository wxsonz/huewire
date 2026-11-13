/* B4: text_put_hex of {0x1e,0x1e,0x2e} gives #1e1e2e (lower case).
** core/text/CONTRACT.md */
#include "text_test.h"

static void	b4_case(t_rgb c, const char *want, const char *what)
{
	char	buf[16];
	t_text	t;

	t = tt_open(buf, sizeof(buf));
	text_put_hex(&t, c);
	HW_CHECK(tt_is(&t, want, what), what);
	HW_CHECK(!t.full, "B4 hex that fits is not full");
}

int	main(void)
{
	hw_session_begin();
	b4_case((t_rgb){0x1e, 0x1e, 0x2e}, "#1e1e2e", "B4 the contract's colour");
	b4_case((t_rgb){0x00, 0x00, 0x00}, "#000000", "B4 zero keeps two digits");
	b4_case((t_rgb){0xff, 0xff, 0xff}, "#ffffff", "B4 ff is lower case");
	b4_case((t_rgb){0xab, 0x0c, 0xde}, "#ab0cde", "B4 channel order r g b");
	return (hw_done());
}
