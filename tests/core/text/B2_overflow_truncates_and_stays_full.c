/* B2: an append that doesn't fit keeps what fits, stays NUL-terminated
** within cap, sets full for good; later appends change nothing.
** core/text/CONTRACT.md */
#include "text_test.h"

#define CANARY 'Z'

/* buf has cap bytes for the text and a canary after them */
static int	b2_canary_ok(const char *buf, size_t cap)
{
	return (buf[cap] == CANARY);
}

static void	b2_put(void)
{
	char	buf[6 + 1];
	t_text	t;

	t = tt_open(buf, 6);
	buf[6] = CANARY;
	text_put(&t, "abc");
	text_put(&t, "defghij");
	HW_CHECK(tt_is(&t, "abcde", "put"), "B2 put keeps what fits");
	HW_CHECK(t.full, "B2 put sets full");
	HW_CHECK(b2_canary_ok(buf, 6), "B2 put writes nothing past cap");
	text_put(&t, "");
	text_put(&t, "k");
	HW_CHECK(tt_is(&t, "abcde", "put after full"), "B2 later puts change nothing");
	HW_CHECK(t.full, "B2 full stays true");
}

static void	b2_putn(void)
{
	char	buf[4 + 1];
	t_text	t;

	t = tt_open(buf, 4);
	buf[4] = CANARY;
	text_putn(&t, "123456", 5);
	HW_CHECK(tt_is(&t, "123", "putn"), "B2 putn keeps what fits");
	HW_CHECK(t.full, "B2 putn sets full");
	HW_CHECK(b2_canary_ok(buf, 4), "B2 putn writes nothing past cap");
}

static void	b2_putf(void)
{
	char	buf[5 + 1];
	t_text	t;

	t = tt_open(buf, 5);
	buf[5] = CANARY;
	text_putf(&t, "%d-%s", 12345, "xyz");
	HW_CHECK(tt_is(&t, "1234", "putf"), "B2 putf keeps what fits");
	HW_CHECK(t.full, "B2 putf sets full");
	HW_CHECK(b2_canary_ok(buf, 5), "B2 putf writes nothing past cap");
	text_putf(&t, "%s", "");
	HW_CHECK(tt_is(&t, "1234", "putf after full"), "B2 later putf changes nothing");
}

static void	b2_cap_one(void)
{
	char	buf[1 + 1];
	t_text	t;
	t_rgb	c = {1, 2, 3};

	t = tt_open(buf, 1);
	buf[1] = CANARY;
	text_put(&t, "a");
	HW_CHECK(tt_is(&t, "", "cap 1"), "B2 cap 1 holds nothing");
	HW_CHECK(t.full, "B2 cap 1: any byte sets full");
	text_put_hex(&t, c);
	text_put_json(&t, "b");
	HW_CHECK(tt_is(&t, "", "cap 1 after"), "B2 cap 1 stays empty");
	HW_CHECK(b2_canary_ok(buf, 1), "B2 cap 1 writes nothing past cap");
}

/* full, then something small that would fit: still nothing */
static void	b2_small_after_full(void)
{
	char	buf[8 + 1];
	t_text	t;

	t = tt_open(buf, 8);
	buf[8] = CANARY;
	text_put(&t, "abcd");
	text_put(&t, "efghijk");
	HW_CHECK(tt_is(&t, "abcdefg", "overflow"), "B2 overflow keeps what fits");
	HW_CHECK(t.full, "B2 overflow sets full");
	text_put(&t, "");
	text_putn(&t, "x", 0);
	HW_CHECK(t.full, "B2 an empty append keeps full true");
	HW_CHECK(tt_is(&t, "abcdefg", "after"), "B2 empty appends change nothing");
	HW_CHECK(b2_canary_ok(buf, 8), "B2 writes nothing past cap");
}

static void	b2_hex(void)
{
	char	buf[5 + 1];
	t_text	t;
	t_rgb	c = {0x1e, 0x1e, 0x2e};

	t = tt_open(buf, 5);
	buf[5] = CANARY;
	text_put_hex(&t, c);
	HW_CHECK(tt_is(&t, "#1e1", "hex"), "B2 hex keeps what fits");
	HW_CHECK(t.full, "B2 hex sets full");
	HW_CHECK(b2_canary_ok(buf, 5), "B2 hex writes nothing past cap");
}

/* json: the cut is byte-level and may split an escape */
static void	b2_json(void)
{
	const char	*whole = "\"a\\nb\\u00e9c\"";
	char		buf[7 + 1];
	t_text		t;

	t = tt_open(buf, 7);
	buf[7] = CANARY;
	text_put_json(&t, "a\nb\xc3\xa9" "c");
	HW_CHECK(t.full, "B2 json sets full");
	HW_CHECK(tt_is(&t, "\"a\\nb\\", "json cut"),
		"B2 json keeps cap-1 bytes, cut inside an escape");
	HW_CHECK(strncmp(t.data, whole, t.len) == 0,
		"B2 json keeps a start of its output");
	HW_CHECK(b2_canary_ok(buf, 7), "B2 json writes nothing past cap");
	text_put(&t, "z");
	HW_CHECK(tt_is(&t, "\"a\\nb\\", "json after full"),
		"B2 later put after json changes nothing");
}

/* a cut may split a UTF-8 sequence */
static void	b2_utf8_split(void)
{
	char	buf[3 + 1];
	t_text	t;

	t = tt_open(buf, 3);
	buf[3] = CANARY;
	text_put(&t, "a\xc3\xa9");
	HW_CHECK(tt_is(&t, "a\xc3", "utf8 cut"),
		"B2 put keeps cap-1 bytes, cut inside a UTF-8 sequence");
	HW_CHECK(t.full, "B2 utf8 cut sets full");
	HW_CHECK(b2_canary_ok(buf, 3), "B2 utf8 cut writes nothing past cap");
}

int	main(void)
{
	hw_session_begin();
	b2_put();
	b2_putn();
	b2_putf();
	b2_cap_one();
	b2_small_after_full();
	b2_hex();
	b2_json();
	b2_utf8_split();
	return (hw_done());
}
