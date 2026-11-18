/* B1: every value of the subset is called back once, in text order, with
** table, key, parent, kind, the decoded value and its line.
** core/toml/CONTRACT.md */
#include "../../lib/hwtest.h"
#include "../../../core/toml/toml.h"

#define DUMP_CAP 8192

typedef struct s_dump
{
	char	buf[DUMP_CAP];
	size_t	len;
	int		over;
}	t_dump;

static void	dump_put(t_dump *d, const char *s, size_t n)
{
	if (d->len + n >= DUMP_CAP)
	{
		d->over = 1;
		return ;
	}
	memcpy(d->buf + d->len, s, n);
	d->len += n;
	d->buf[d->len] = '\0';
}

static void	dump_puts(t_dump *d, const char *s)
{
	dump_put(d, s, strlen(s));
}

/* the bytes of s, with \ \n \t and non-printable bytes made visible */
static void	dump_bytes(t_dump *d, const char *s)
{
	char			hex[8];
	unsigned char	c;

	for (; *s; s++)
	{
		c = (unsigned char)*s;
		if (c == '\\')
			dump_puts(d, "\\\\");
		else if (c == '\n')
			dump_puts(d, "\\n");
		else if (c == '\t')
			dump_puts(d, "\\t");
		else if (c < 0x20 || c >= 0x7f)
		{
			snprintf(hex, sizeof(hex), "\\x%02x", c);
			dump_puts(d, hex);
		}
		else
			dump_put(d, s, 1);
	}
}

static const char	*g_kind[] = {"STRING", "BOOL", "INT", "ARRAY", "TABLE"};

/* one line per item: "<line> <table>|<key>|<parent or ->|<KIND> <value>" */
static t_err	on_item(void *ctx, const t_toml_item *it)
{
	t_dump	*d;
	char	num[64];

	d = ctx;
	snprintf(num, sizeof(num), "%u ", (unsigned)it->line);
	dump_puts(d, num);
	dump_bytes(d, it->table ? it->table : "(null)");
	dump_puts(d, "|");
	dump_bytes(d, it->key ? it->key : "(null)");
	dump_puts(d, "|");
	dump_bytes(d, it->parent ? it->parent : "-");
	dump_puts(d, "|");
	if ((unsigned)it->kind >= TOML_KIND_COUNT)
	{
		dump_puts(d, "BADKIND\n");
		return (ERR_OK);
	}
	dump_puts(d, g_kind[it->kind]);
	if (it->kind == TOML_STRING)
	{
		dump_puts(d, " <");
		dump_bytes(d, it->str ? it->str : "(null)");
		dump_puts(d, ">");
	}
	else if (it->kind == TOML_BOOL)
		dump_puts(d, it->boolean ? " true" : " false");
	else if (it->kind == TOML_INT)
	{
		snprintf(num, sizeof(num), " %lld", (long long)it->num);
		dump_puts(d, num);
	}
	dump_puts(d, "\n");
	return (ERR_OK);
}

static void	expect_n(const char *name, const char *text, size_t len,
				const char *want)
{
	static t_dump	d;
	char			ebuf[512];
	t_text			err;
	t_toml_cb		cb;
	t_err			r;

	memset(&d, 0, sizeof(d));
	err = (t_text){ebuf, sizeof(ebuf), 0, false};
	ebuf[0] = '\0';
	cb = (t_toml_cb){on_item, &d};
	r = toml_read(text, len, &cb, &err);
	if (r != ERR_OK)
		fprintf(stderr, "%s: toml_read returned %d, err: %s\n", name,
			(int)r, ebuf);
	HW_CHECK(r == ERR_OK, name);
	HW_CHECK(!d.over, "dump buffer too small");
	if (strcmp(d.buf, want) != 0)
		fprintf(stderr, "%s: callbacks differ\n--- got\n%s--- want\n%s---\n",
			name, d.buf, want);
	HW_CHECK(strcmp(d.buf, want) == 0, name);
}

static void	expect(const char *name, const char *text, const char *want)
{
	expect_n(name, text, strlen(text), want);
}

int	main(void)
{
	static const char	tail[] = "a = 1b = 2";

	hw_session_begin();
	expect("B1 empty text calls nothing", "", "");
	expect("B1 comments and blank lines call nothing",
		"# only a comment\n\n   # another\n\t\n", "");
	expect("B1 scalars: bare and quoted keys, strings, bools, ints",
		"# top\n"
		"a = \"x\"   # after a value\n"
		"b = 'C:\\dir\\n'\n"
		"\"q k\" = true\n"
		"d=false\n"
		"e = -42\n"
		"f = 0\n"
		"g = 9223372036854775807\n"
		"h = -9223372036854775808\n"
		"key-1_A = +7\n"
		"empty = \"\"\n"
		"hash = \"no # comment\"\n",
		"2 |a|-|STRING <x>\n"
		"3 |b|-|STRING <C:\\\\dir\\\\n>\n"
		"4 |q k|-|BOOL true\n"
		"5 |d|-|BOOL false\n"
		"6 |e|-|INT -42\n"
		"7 |f|-|INT 0\n"
		"8 |g|-|INT 9223372036854775807\n"
		"9 |h|-|INT -9223372036854775808\n"
		"10 |key-1_A|-|INT 7\n"
		"11 |empty|-|STRING <>\n"
		"12 |hash|-|STRING <no # comment>\n");
	expect("B1 basic string escapes are decoded",
		"s = \"a\\\"b\\\\c\\nd\\te\\u00e9\\u20AC\"\n",
		"1 |s|-|STRING <a\"b\\\\c\\nd\\te\\xc3\\xa9\\xe2\\x82\\xac>\n");
	expect("B1 multi-line array, trailing comma, comments inside",
		"arr = [\n"
		"  1,\n"
		"  \"two\", # a comment\n"
		"\n"
		"  true,\n"
		"]\n"
		"empty = []\n"
		"nest = [[1, 2], []]\n",
		"1 |arr|-|ARRAY\n"
		"2 |arr|-|INT 1\n"
		"3 |arr|-|STRING <two>\n"
		"5 |arr|-|BOOL true\n"
		"7 |empty|-|ARRAY\n"
		"8 |nest|-|ARRAY\n"
		"8 |nest|-|ARRAY\n"
		"8 |nest|-|INT 1\n"
		"8 |nest|-|INT 2\n"
		"8 |nest|-|ARRAY\n");
	expect("B1 one-line inline tables, nested, quoted keys, empty",
		"t = { a = 1, \"b c\" = 'x', u = { v = true } }\n"
		"acc = { \"~/.claude\" = \"blue\", \"~/.claude-c\" = \"red\" }\n"
		"e = {}\n",
		"1 |t|-|TABLE\n"
		"1 |a|t|INT 1\n"
		"1 |b c|t|STRING <x>\n"
		"1 |u|t|TABLE\n"
		"1 |v|u|BOOL true\n"
		"2 |acc|-|TABLE\n"
		"2 |~/.claude|acc|STRING <blue>\n"
		"2 |~/.claude-c|acc|STRING <red>\n"
		"3 |e|-|TABLE\n");
	expect("B1 [table] and [[table]] headers name the table",
		"top = 1\n"
		"[srv]\n"
		"a = 1\n"
		"[[skins]]\n"
		"n = \"x\"\n"
		"[[skins]]\n"
		"n = \"y\"\n"
		"keep = [\n"
		"  \"a\",\n"
		"]\n"
		"[other-t]\n"
		"top = 2\n",
		"1 |top|-|INT 1\n"
		"3 srv|a|-|INT 1\n"
		"5 skins|n|-|STRING <x>\n"
		"7 skins|n|-|STRING <y>\n"
		"8 skins|keep|-|ARRAY\n"
		"9 skins|keep|-|STRING <a>\n"
		"12 other-t|top|-|INT 2\n");
	expect("B1 no newline at the end", "a = 1", "1 |a|-|INT 1\n");
	expect_n("B1 reads len bytes, not up to a NUL", tail, 5,
		"1 |a|-|INT 1\n");
	/* the parent of an array element inside an inline table is that
	** table's key, like its entries; the array's key is the element key */
	expect("B1 an array in an inline table: elements have the table as parent",
		"t = { a = [1, \"x\"], b = 2, c = [] }\n"
		"u = { v = { w = [true, [3]] } }\n",
		"1 |t|-|TABLE\n"
		"1 |a|t|ARRAY\n"
		"1 |a|t|INT 1\n"
		"1 |a|t|STRING <x>\n"
		"1 |b|t|INT 2\n"
		"1 |c|t|ARRAY\n"
		"2 |u|-|TABLE\n"
		"2 |v|u|TABLE\n"
		"2 |w|v|ARRAY\n"
		"2 |w|v|BOOL true\n"
		"2 |w|v|ARRAY\n"
		"2 |w|v|INT 3\n");
	/* contract B2 accepts these though plain TOML refuses them: each
	** value is still called back, with a leading zero read as decimal
	** (the contract is silent on the value; this is what the code does) */
	expect("B1 leading-zero integers read as decimal",
		"a = 007\nb = -0012\nc = +00\nd = [01, 02]\ne = { f = 09 }\n",
		"1 |a|-|INT 7\n"
		"2 |b|-|INT -12\n"
		"3 |c|-|INT 0\n"
		"4 |d|-|ARRAY\n"
		"4 |d|-|INT 1\n"
		"4 |d|-|INT 2\n"
		"5 |e|-|TABLE\n"
		"5 |f|e|INT 9\n");
	expect("B1 a repeated [table] header is called back like any other",
		"[t]\na = 1\n[u]\nb = 1\n[t]\nc = 1\n",
		"2 t|a|-|INT 1\n"
		"4 u|b|-|INT 1\n"
		"6 t|c|-|INT 1\n");
	return (hw_done());
}
