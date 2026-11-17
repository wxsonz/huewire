/* B2: json: Claude's settings.json shape: only the top-level string
** value's bytes change; set back to old == the original.
** core/settings/CONTRACT.md */
#include "settings_test.h"

/* the shape of a real settings.json: nested objects, arrays, a "theme"
** inside one, brackets and quotes inside strings */
#define SHAPE "{\n  \"env\": {\"theme\": \"nested\", \"A\": \"x}\"},\n" \
	"  \"model\": \"m\",\n  \"hooks\": {\"Stop\": [{\"hooks\": [{\"type\":" \
	" \"command\", \"command\": \"echo \\\"theme\\\": ]\"}]}]},\n" \
	"  \"enabledPlugins\": {\"a@b\": true, \"n\": null, \"f\": 1.5e3},\n" \
	"  \"theme\": \"dark\",\n  \"autoMode\": {\"theme\": \"z\"}\n}\n"

static void	b2_replaces_only_the_value(void)
{
	t_st			r;
	t_setting_in	in;
	const char		*at;
	size_t			n;

	in = st_in(SHAPE, NULL, "theme", "custom:huewire");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_OK, "B2 theme is found");
	HW_CHECK(strcmp(r.old, "dark") == 0, "B2 old is the old value");
	at = strstr(SHAPE, "\"theme\": \"dark\"");
	n = (size_t)(at - SHAPE) + strlen("\"theme\": ");
	HW_CHECK(memcmp(r.buf, SHAPE, n) == 0
		&& strncmp(r.buf + n, "\"custom:huewire\"", 16) == 0
		&& strcmp(r.buf + n + 16, SHAPE + n + 6) == 0,
		"B2 only the top-level value's bytes change");
}

static void	b2_set_back_is_the_original(void)
{
	t_st			r;
	t_st			back;
	t_setting_in	in;

	in = st_in(SHAPE, NULL, "theme", "custom:huewire");
	st_json(&r, &in);
	in = st_in(r.buf, NULL, "theme", r.old);
	in.value = "dark";
	st_json(&back, &in);
	HW_CHECK(st_is(&back, ERR_OK, SHAPE, "back") && strcmp(back.old,
			"custom:huewire") == 0, "B2 set back to old == the original");
}

static void	b2_escapes(void)
{
	t_st			r;
	t_st			back;
	t_setting_in	in;
	const char		*x = "{\"theme\":\"a\\\"b\\\\c\\n\\u00e9\\ud83d\\ude00\"}";

	in = st_in(x, NULL, "theme", "q\"\\\n\t");
	st_json(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "{\"theme\":\"q\\\"\\\\\\n\\t\"}", "esc")
		&& strcmp(r.old, "a\"b\\c\n\xc3\xa9\xf0\x9f\x98\x80") == 0,
		"B2 the value is escaped, old is unescaped");
	in = st_in(r.buf, NULL, "theme", "a");
	st_json(&back, &in);
	HW_CHECK(strcmp(back.old, "q\"\\\n\t") == 0, "B2 escapes round trip");
}

static void	b2_not_found_and_bad(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("{\"a\": {\"theme\": \"x\"}}", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B2 a nested theme is not it");
	in = st_in("{\"theme\": 3, \"x\": 1}", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B2 not a string: NOT_FOUND");
	in = st_in("{}", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B2 an empty object: NOT_FOUND");
	in = st_in("[\"theme\"]", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_BAD_INPUT, "B2 an array is BAD_INPUT");
	in = st_in("", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_BAD_INPUT, "B2 empty text is BAD_INPUT");
	in = st_in("{\"a\" 1}", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_BAD_INPUT, "B2 a member without a colon is BAD");
	in = st_in("{\"a\": \"unterminated", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_BAD_INPUT, "B2 an unterminated string is BAD");
	in = st_in("{\"a\": [1, 2", NULL, "theme", "v");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_BAD_INPUT, "B2 an unclosed array is BAD");
}

int	main(void)
{
	b2_replaces_only_the_value();
	b2_set_back_is_the_original();
	b2_escapes();
	b2_not_found_and_bad();
	return (hw_done());
}
