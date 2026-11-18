/* B2: bad syntax, unsupported forms, a key set twice, over 256 keys or
** over 16 deep: ERR_BAD_INPUT and one err line "config.toml:<line>: <what>".
** core/toml/CONTRACT.md */
#include "../../lib/hwtest.h"
#include "../../../core/toml/toml.h"

#define BIG_CAP 16384

static t_err	on_item(void *ctx, const t_toml_item *it)
{
	(void)it;
	(*(size_t *)ctx)++;
	return (ERR_OK);
}

static t_err	run(const char *text, size_t len, char *ebuf, size_t ecap)
{
	t_text		err;
	t_toml_cb	cb;
	size_t		calls;

	calls = 0;
	ebuf[0] = '\0';
	err = (t_text){ebuf, ecap, 0, false};
	cb = (t_toml_cb){on_item, &calls};
	return (toml_read(text, len, &cb, &err));
}

/* line 0: any line number */
static void	expect_bad(const char *name, const char *text, unsigned line)
{
	char		ebuf[512];
	char		prefix[64];
	const char	*nl;
	const char	*what;
	t_err		r;
	int			ok;

	r = run(text, strlen(text), ebuf, sizeof(ebuf));
	if (r != ERR_BAD_INPUT)
		fprintf(stderr, "%s: returned %d, want ERR_BAD_INPUT (%d)\n",
			name, (int)r, (int)ERR_BAD_INPUT);
	HW_CHECK(r == ERR_BAD_INPUT, name);
	if (line)
		snprintf(prefix, sizeof(prefix), "config.toml:%u: ", line);
	else
		snprintf(prefix, sizeof(prefix), "config.toml:");
	ok = strncmp(ebuf, prefix, strlen(prefix)) == 0;
	what = strstr(ebuf, ": ");
	if (!line && ok)
	{
		what = ebuf + strlen(prefix);
		ok = *what >= '1' && *what <= '9';
		while (*what >= '0' && *what <= '9')
			what++;
		ok = ok && strncmp(what, ": ", 2) == 0;
	}
	ok = ok && what && what[2] != '\0' && what[2] != '\n';
	nl = strchr(ebuf, '\n');
	ok = ok && (nl == NULL || nl[1] == '\0');
	if (!ok)
		fprintf(stderr, "%s: err is \"%s\", want one line \"%s<what>\"\n",
			name, ebuf, line ? prefix : "config.toml:<line>: ");
	HW_CHECK(ok, name);
}

static void	expect_ok(const char *name, const char *text)
{
	char	ebuf[512];
	t_err	r;

	r = run(text, strlen(text), ebuf, sizeof(ebuf));
	if (r != ERR_OK)
		fprintf(stderr, "%s: returned %d, err: %s\n", name, (int)r, ebuf);
	HW_CHECK(r == ERR_OK, name);
}

/* n keys "k<i> = 1", one a line, after head */
static const char	*keys_lines(char *buf, size_t cap, const char *head,
						int n)
{
	size_t	len;
	int		i;

	len = (size_t)snprintf(buf, cap, "%s", head);
	for (i = 0; i < n && len < cap; i++)
		len += (size_t)snprintf(buf + len, cap - len, "k%d = 1\n", i);
	HW_CHECK(len < cap, "keys_lines: buffer too small");
	return (buf);
}

/* t = { k0 = 1, ... } with n keys */
static const char	*keys_inline(char *buf, size_t cap, int n)
{
	size_t	len;
	int		i;

	len = (size_t)snprintf(buf, cap, "t = {");
	for (i = 0; i < n && len < cap; i++)
		len += (size_t)snprintf(buf + len, cap - len, "%s k%d = 1",
				i ? "," : "", i);
	if (len < cap)
		len += (size_t)snprintf(buf + len, cap - len, " }\n");
	HW_CHECK(len < cap, "keys_inline: buffer too small");
	return (buf);
}

/* a = [[[...1...]]] n deep, or a = {b={b=...{b=1}}} n deep */
static const char	*nested(char *buf, size_t cap, int n, int table)
{
	size_t	len;
	int		i;

	len = (size_t)snprintf(buf, cap, "a = ");
	for (i = 0; i < n && len < cap; i++)
		len += (size_t)snprintf(buf + len, cap - len, "%s", table ? "{b=" : "[");
	if (len < cap)
		len += (size_t)snprintf(buf + len, cap - len, "1");
	for (i = 0; i < n && len < cap; i++)
		len += (size_t)snprintf(buf + len, cap - len, "%s", table ? "}" : "]");
	if (len < cap)
		len += (size_t)snprintf(buf + len, cap - len, "\n");
	HW_CHECK(len < cap, "nested: buffer too small");
	return (buf);
}

/* head, n times c, then tail: a string or key of n bytes */
static const char	*long_text(char *buf, size_t cap, const char *head,
						size_t n, const char *tail)
{
	size_t	len;

	len = (size_t)snprintf(buf, cap, "%s", head);
	HW_CHECK(len + n + strlen(tail) < cap, "long_text: buffer too small");
	memset(buf + len, 'x', n);
	len += n;
	snprintf(buf + len, cap - len, "%s", tail);
	return (buf);
}

int	main(void)
{
	static char	big[BIG_CAP];

	hw_session_begin();
	expect_bad("B2 no value", "a = 1\nb =\n", 2);
	expect_bad("B2 no equals sign", "a 1\n", 1);
	expect_bad("B2 no key", "= 1\n", 1);
	expect_bad("B2 two values on one line", "a = 1 2\n", 1);
	expect_bad("B2 unknown bare value", "\n\na = tru\n", 3);
	expect_bad("B2 unterminated string", "a = \"abc\n", 1);
	expect_bad("B2 unterminated literal string", "a = 'abc\n", 1);
	expect_bad("B2 unterminated header", "x = 1\n[t\n", 2);
	expect_bad("B2 unclosed array", "a = [1, 2\n", 0);
	expect_bad("B2 two commas in an array", "a = [1,,2]\n", 1);
	expect_bad("B2 unclosed inline table", "t = { a = 1\n", 0);
	expect_bad("B2 inline table over two lines", "t = { a = 1,\nb = 2 }\n",
		0);
	expect_bad("B2 trailing comma in inline table", "t = { a = 1, }\n", 1);
	expect_bad("B2 bad character in a bare key", "a$ = 1\n", 1);
	expect_bad("B2 unknown escape", "a = \"\\q\"\n", 1);
	expect_bad("B2 dotted key", "x = 1\na.b = 1\n", 2);
	expect_bad("B2 dotted key in an inline table", "t = { a.b = 1 }\n", 1);
	expect_bad("B2 float", "a = 1.5\n", 1);
	expect_bad("B2 float with exponent", "a = 1e3\n", 1);
	expect_bad("B2 inf", "a = inf\n", 1);
	expect_bad("B2 nan", "a = nan\n", 1);
	expect_bad("B2 hex integer", "a = 0x1f\n", 1);
	expect_bad("B2 date", "a = 2024-01-01\n", 1);
	expect_bad("B2 time", "a = 07:32:00\n", 1);
	expect_bad("B2 date-time", "a = 1979-05-27T07:32:00Z\n", 1);
	expect_bad("B2 multi-line basic string", "a = \"\"\"x\"\"\"\n", 1);
	expect_bad("B2 multi-line literal string", "a = '''x'''\n", 1);
	expect_bad("B2 key set twice at the top", "a = 1\nb = 2\na = 3\n", 3);
	expect_bad("B2 quoted and bare key the same", "a = 1\n\"a\" = 2\n", 2);
	expect_bad("B2 key set twice in a table", "[t]\na = 1\na = 2\n", 3);
	expect_bad("B2 key set twice in an inline table", "t = { a = 1, a = 2 }\n",
		1);
	expect_ok("B2 same key in different tables is fine",
		"a = 1\n[t]\na = 2\n[[s]]\na = 3\n[[s]]\na = 4\nt2 = { a = 5 }\n");
	expect_ok("B2 256 keys at the top is fine",
		keys_lines(big, sizeof(big), "", 256));
	expect_bad("B2 257 keys at the top",
		keys_lines(big, sizeof(big), "", 257), 257);
	expect_ok("B2 256 keys in a table is fine",
		keys_lines(big, sizeof(big), "[t]\n", 256));
	expect_bad("B2 257 keys in a table",
		keys_lines(big, sizeof(big), "[t]\n", 257), 258);
	expect_ok("B2 256 keys in an inline table is fine",
		keys_inline(big, sizeof(big), 256));
	expect_bad("B2 257 keys in an inline table",
		keys_inline(big, sizeof(big), 257), 1);
	expect_ok("B2 arrays 15 deep are fine", nested(big, sizeof(big), 15, 0));
	expect_bad("B2 arrays 17 deep", nested(big, sizeof(big), 17, 0), 1);
	expect_bad("B2 arrays 40 deep", nested(big, sizeof(big), 40, 0), 1);
	expect_ok("B2 inline tables 15 deep are fine",
		nested(big, sizeof(big), 15, 1));
	expect_bad("B2 inline tables 17 deep", nested(big, sizeof(big), 17, 1), 1);
	/* the cap is 4095 bytes of the decoded string or key, the contract's
	** "over 4095 bytes" (4096 is the first refused) */
	expect_ok("B2 a string of 4095 bytes is fine",
		long_text(big, sizeof(big), "a = \"", 4095, "\"\n"));
	expect_bad("B2 a string of 4096 bytes",
		long_text(big, sizeof(big), "a = \"", 4096, "\"\n"), 1);
	expect_bad("B2 a literal string of 4096 bytes",
		long_text(big, sizeof(big), "a = '", 4096, "'\n"), 1);
	expect_bad("B2 a string of 4096 bytes in an array",
		long_text(big, sizeof(big), "a = [\n\"", 4096, "\"\n]\n"), 2);
	expect_bad("B2 a string of 4096 bytes in an inline table",
		long_text(big, sizeof(big), "t = { a = \"", 4096, "\" }\n"), 1);
	expect_ok("B2 a bare key of 4095 bytes is fine",
		long_text(big, sizeof(big), "", 4095, " = 1\n"));
	expect_bad("B2 a bare key of 4096 bytes",
		long_text(big, sizeof(big), "", 4096, " = 1\n"), 1);
	expect_bad("B2 a quoted key of 4096 bytes",
		long_text(big, sizeof(big), "\"", 4096, "\" = 1\n"), 1);
	expect_bad("B2 a key of 4096 bytes in an inline table",
		long_text(big, sizeof(big), "t = { ", 4096, " = 1 }\n"), 1);
	/* huewire ignores every table, so plain TOML's refusals are accepted */
	expect_ok("B2 a repeated [table] header is accepted",
		"[t]\na = 1\n[u]\nb = 1\n[t]\nc = 1\n");
	expect_ok("B2 a repeated [table] header repeats its keys too",
		"[t]\na = 1\n[t]\na = 2\n");
	expect_ok("B2 a header named like a top-level key is accepted",
		"a = 1\n[a]\nb = 1\n");
	expect_ok("B2 integers with leading zeros are accepted",
		"a = 007\nb = -0012\nc = +00\nd = [01, 02]\ne = { f = 09 }\n");
	return (hw_done());
}
