/* B1: calls that fit leave their output in order, NUL-terminated, len is
** its length, full is false. core/text/CONTRACT.md */
#include "text_test.h"

static void	b1_init_is_empty(void)
{
	char	buf[1];
	t_text	t;

	t = tt_open(buf, 1);
	HW_CHECK(tt_is(&t, "", "cap 1"), "B1 init: empty text over cap 1");
}

static void	b1_every_call_in_order(void)
{
	char	buf[128];
	t_text	t;
	t_rgb	c = {0xab, 0x00, 0xff};

	t = tt_open(buf, sizeof(buf));
	text_put(&t, "ab");
	text_putn(&t, "cdefg", 2);
	text_putf(&t, "[%d]", 42);
	text_put_json(&t, "x\"y");
	text_put_hex(&t, c);
	HW_CHECK(tt_is(&t, "abcd[42]\"x\\\"y\"#ab00ff", "all calls"),
		"B1 every call appends in order");
	HW_CHECK(!t.full, "B1 full stays false when everything fits");
}

static void	b1_empty_appends_change_nothing(void)
{
	char	buf[16];
	t_text	t;

	t = tt_open(buf, sizeof(buf));
	text_put(&t, "");
	text_putn(&t, "abc", 0);
	text_putf(&t, "%s", "");
	HW_CHECK(tt_is(&t, "", "empty appends"), "B1 empty appends add nothing");
	HW_CHECK(!t.full, "B1 empty appends leave full false");
}

static void	b1_exact_fit(void)
{
	char	buf[4];
	t_text	t;

	t = tt_open(buf, sizeof(buf));
	text_put(&t, "ab");
	text_put(&t, "c");
	HW_CHECK(tt_is(&t, "abc", "exact fit"), "B1 cap-1 bytes fit");
	HW_CHECK(!t.full, "B1 an exact fit is not full");
	text_put(&t, "");
	HW_CHECK(!t.full, "B1 an empty append to an exact fit is not full");
}

static void	b1_putn_stops_at_n(void)
{
	char	buf[16];
	t_text	t;

	t = tt_open(buf, sizeof(buf));
	text_putn(&t, "hello world", 5);
	HW_CHECK(tt_is(&t, "hello", "putn 5"), "B1 putn appends n bytes only");
}

int	main(void)
{
	hw_session_begin();
	b1_init_is_empty();
	b1_every_call_in_order();
	b1_empty_appends_change_nothing();
	b1_exact_fit();
	b1_putn_stops_at_n();
	return (hw_done());
}
