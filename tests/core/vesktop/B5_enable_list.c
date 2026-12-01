/* B5: vesktop_enable puts "huewire.theme.css" in or out of the top-level
** "enabledThemes" list, every other byte kept. core/vesktop/CONTRACT.md */
#include "vesktop_test.h"

#define ENTRY "\"huewire.theme.css\""

static char	g_a[8192];
static char	g_b[8192];

/* vesktop_enable(in, add) into buf; its error, the text in *out */
static t_err	run(const char *in, bool add, char *buf, const char **out)
{
	t_text	t;
	t_err	e;

	t = text_init(buf, sizeof(g_a));
	e = vesktop_enable(in, in ? strlen(in) : 0, add, &t);
	*out = buf;
	return (e);
}

/* add gives want; add twice == once; remove(add(x)) == x */
static void	round_trip(const char *x, const char *want, const char *what)
{
	const char	*a;
	const char	*b;

	fprintf(stderr, "-- %s\n", what);
	HW_CHECK(run(x, true, g_a, &a) == ERR_OK, "add: ERR_OK");
	HW_CHECK(strcmp(a, want) == 0, "add: the text wanted");
	if (strcmp(a, want) != 0)
		fprintf(stderr, "got:\n%s\nwant:\n%s\n", a, want);
	HW_CHECK(run(a, true, g_b, &b) == ERR_OK && strcmp(b, a) == 0,
		"add twice == once");
	HW_CHECK(run(a, false, g_b, &b) == ERR_OK && strcmp(b, x) == 0,
		"remove(add(x)) == x");
	HW_CHECK(run(x, false, g_b, &b) == ERR_OK && strcmp(b, x) == 0,
		"remove when absent == x");
}

static void	fails(const char *x, t_err want, const char *what)
{
	const char	*a;

	HW_CHECK(run(x, true, g_a, &a) == want, what);
	HW_CHECK(run(x, false, g_a, &a) == want, what);
}

int	main(void)
{
	const char	*a;

	round_trip("{\"enabledThemes\": []}", "{\"enabledThemes\": [" ENTRY "]}",
		"empty list");
	round_trip("{\"enabledThemes\": [ ]}", "{\"enabledThemes\": [" ENTRY " ]}",
		"empty list with a space");
	round_trip("{\"enabledThemes\":[\"a.css\"]}",
		"{\"enabledThemes\":[\"a.css\"," ENTRY "]}", "one entry, compact");
	round_trip("{\n    \"useQuickCss\": true,\n    \"enabledThemes\": [\n"
		"        \"a.css\",\n        \"b.css\"\n    ],\n    \"x\": 1\n}\n",
		"{\n    \"useQuickCss\": true,\n    \"enabledThemes\": [\n"
		"        \"a.css\",\n        \"b.css\",\n        " ENTRY "\n    ],\n"
		"    \"x\": 1\n}\n", "Vencord's pretty-printed list");
	round_trip("{\"plugins\": {\"enabledThemes\": [\"n\"], \"s\": \"]\"}, "
		"\"t\": [1, [2]], \"enabledThemes\": []}",
		"{\"plugins\": {\"enabledThemes\": [\"n\"], \"s\": \"]\"}, "
		"\"t\": [1, [2]], \"enabledThemes\": [" ENTRY "]}",
		"a nested key is not it; the key last");
	round_trip("{\"enabledThemes\": [\"a\\\"]\"], \"b\": 2}",
		"{\"enabledThemes\": [\"a\\\"]\"," ENTRY "], \"b\": 2}",
		"an escaped quote in an entry");
	HW_CHECK(run("{\"enabledThemes\": [" ENTRY ", \"a\"]}", false, g_a, &a)
		== ERR_OK && strcmp(a, "{\"enabledThemes\": [\"a\"]}") == 0,
		"remove the first of two");
	HW_CHECK(run("{\"enabledThemes\": [\"a\", " ENTRY ", \"b\"]}", false, g_a,
			&a) == ERR_OK && strcmp(a, "{\"enabledThemes\": [\"a\", \"b\"]}")
		== 0, "remove the middle one");
	HW_CHECK(run("\r\n{\"enabledThemes\": []}", true, g_a, &a) == ERR_OK,
		"whitespace before the object");
	fails(NULL, ERR_NOT_FOUND, "no file: ERR_NOT_FOUND");
	fails("{\"other\": []}", ERR_NOT_FOUND, "no key: ERR_NOT_FOUND");
	fails("{\"enabledThemes\": \"x\"}", ERR_NOT_FOUND,
		"not an array: ERR_NOT_FOUND");
	fails("{}", ERR_NOT_FOUND, "empty object: ERR_NOT_FOUND");
	fails("{\"enabledThemes\": [", ERR_NOT_FOUND,
		"an unended list: ERR_NOT_FOUND");
	fails("[\"enabledThemes\"]", ERR_BAD_INPUT, "not an object: ERR_BAD_INPUT");
	fails("", ERR_BAD_INPUT, "empty text: ERR_BAD_INPUT");
	HW_CHECK(run("{\"enabledThemes\": [1]}", true, g_a, &a) == ERR_OK
		&& strcmp(a, "{\"enabledThemes\": [1," ENTRY "]}") == 0,
		"a number entry is kept");
	return (hw_done());
}
