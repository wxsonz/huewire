/* B3: colour_parse: #1E1E2E, 1e1e2e, "#abc" (= #aabbcc) and " #1e1e2e "
** parse; #1e1e2, #ggg, cell-foreground and "" fail, out untouched. */
#include "colour_ref.h"

static void	accepts(const char *s, size_t n, unsigned want)
{
	t_rgb	c;
	char	msg[128];

	c = ref_rgb(0x123456);
	snprintf(msg, sizeof(msg), "'%.*s' parses to #%06x", (int)n, s, want);
	HW_CHECK(colour_parse(s, n, &c) && ref_eq(c, ref_rgb(want)), msg);
}

static void	rejects(const char *s, size_t n)
{
	t_rgb	c;
	char	msg[128];
	bool	ok;

	c = ref_rgb(0x123456);
	ok = colour_parse(s, n, &c);
	snprintf(msg, sizeof(msg), "'%.*s' fails", (int)n, s);
	HW_CHECK(!ok, msg);
	snprintf(msg, sizeof(msg), "'%.*s' leaves out untouched", (int)n, s);
	HW_CHECK(ref_eq(c, ref_rgb(0x123456)), msg);
}

#define ACCEPTS(s, v) accepts((s), sizeof(s) - 1, (v))
#define REJECTS(s) rejects((s), sizeof(s) - 1)

int	main(void)
{
	/* the contract's cases */
	ACCEPTS("#1E1E2E", 0x1e1e2e);
	ACCEPTS("1e1e2e", 0x1e1e2e);
	ACCEPTS("\"#abc\"", 0xaabbcc);
	ACCEPTS(" #1e1e2e ", 0x1e1e2e);
	REJECTS("#1e1e2");
	REJECTS("#ggg");
	REJECTS("cell-foreground");
	REJECTS("");
	/* any case, 3 digits without '#' */
	ACCEPTS("#ABC", 0xaabbcc);
	ACCEPTS("abc", 0xaabbcc);
	ACCEPTS("#000000", 0x000000);
	ACCEPTS("#FfFfFf", 0xffffff);
	/* not 3 or 6 digits, two '#', nothing left after trimming */
	REJECTS("##abc");
	REJECTS("#abcd");
	REJECTS("#abcde");
	REJECTS("#1e1e2e2");
	REJECTS("0x1e1e2e");
	REJECTS("-1e1e2");
	REJECTS("#");
	REJECTS("\"");
	REJECTS("   ");
	/* only n bytes are read: the rest of the buffer is not the colour */
	accepts("#abcdef", 4, 0xaabbcc);
	rejects("#abcdef", 3);
	rejects("#abcdef", 0);
	accepts("1e1e2e!!", 6, 0x1e1e2e);
	return (hw_done());
}
