/* B3: text_put_json escapes as Python's json.dumps (ensure_ascii on);
** invalid UTF-8 replaced as s.decode("utf-8", "replace"), then \ufffd.
** Expected strings computed with python3 json.dumps when this test was
** written. core/text/CONTRACT.md */
#include "text_test.h"

static void	b3_case(const char *in, const char *want, const char *what)
{
	char	buf[256];
	t_text	t;

	t = tt_open(buf, sizeof(buf));
	text_put_json(&t, in);
	HW_CHECK(tt_is(&t, want, what), what);
	HW_CHECK(!t.full, "B3 a json string that fits is not full");
}

int	main(void)
{
	hw_session_begin();
	b3_case("", "\"\"", "B3 empty string is two quotes");
	b3_case("plain", "\"plain\"", "B3 plain ASCII is only quoted");
	b3_case("a/b ~", "\"a/b ~\"", "B3 slash, space, tilde not escaped");
	b3_case("q\"b\\s", "\"q\\\"b\\\\s\"", "B3 quote and backslash");
	b3_case("\b\f\n\r\t", "\"\\b\\f\\n\\r\\t\"",
		"B3 \\b \\f \\n \\r \\t two-character escapes");
	b3_case("\x01\x1f\x7f", "\"\\u0001\\u001f\\u007f\"",
		"B3 other controls and 0x7f as lower-case \\u00XX");
	b3_case("\xc2\x80", "\"\\u0080\"", "B3 U+0080");
	b3_case("\xc3\xa9", "\"\\u00e9\"", "B3 two-byte UTF-8, lower-case hex");
	b3_case("\xe2\x82\xac", "\"\\u20ac\"", "B3 three-byte UTF-8");
	b3_case("\xef\xbf\xbf", "\"\\uffff\"", "B3 U+FFFF");
	b3_case("\xf0\x9f\x98\x80", "\"\\ud83d\\ude00\"",
		"B3 above U+FFFF as a surrogate pair");
	b3_case("\xf4\x8f\xbf\xbf", "\"\\udbff\\udfff\"",
		"B3 U+10FFFF as a surrogate pair");
	b3_case("x\xc3\xa9y\n", "\"x\\u00e9y\\n\"", "B3 mixed");
	b3_case("\xe2\x82", "\"\\ufffd\"",
		"B3 cut-off sequence is one U+FFFD (maximal subpart)");
	b3_case("\xe2\x82x", "\"\\ufffdx\"",
		"B3 cut-off sequence before ASCII: one U+FFFD, ASCII kept");
	b3_case("\xc0\xaf", "\"\\ufffd\\ufffd\"",
		"B3 overlong is two U+FFFD");
	b3_case("\xed\xa0\x80", "\"\\ufffd\\ufffd\\ufffd\"",
		"B3 encoded surrogate is three U+FFFD");
	b3_case("a\xff" "b", "\"a\\ufffdb\"", "B3 0xff is one U+FFFD");
	b3_case("\x80", "\"\\ufffd\"", "B3 lone continuation byte");
	b3_case("\xf0\x9f\x98", "\"\\ufffd\"",
		"B3 cut-off four-byte sequence is one U+FFFD");
	b3_case("\xf5\x80", "\"\\ufffd\\ufffd\"",
		"B3 0xf5 lead (above U+10FFFF) is two U+FFFD");
	return (hw_done());
}
