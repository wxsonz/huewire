/* B1: each value's header is the line of the [table]/[[table]] header it
** is under, 0 at the top level. core/toml/CONTRACT.md (Publishes, B1) */
#include "../../lib/hwtest.h"
#include "../../../core/toml/toml.h"

#define DUMP_CAP 4096

typedef struct s_dump
{
	char	buf[DUMP_CAP];
	size_t	len;
	int		over;
}	t_dump;

static const char	*g_kind[] = {"STRING", "BOOL", "INT", "ARRAY", "TABLE"};

/* one line per item: "<line> h<header> <table>|<key>|<parent or -> <KIND>" */
static t_err	on_item(void *ctx, const t_toml_item *it)
{
	t_dump	*d;
	int		n;

	d = ctx;
	n = snprintf(d->buf + d->len, DUMP_CAP - d->len, "%u h%u %s|%s|%s %s\n",
			(unsigned)it->line, (unsigned)it->header,
			it->table ? it->table : "(null)", it->key ? it->key : "(null)",
			it->parent ? it->parent : "-",
			(unsigned)it->kind < TOML_KIND_COUNT ? g_kind[it->kind]
			: "BADKIND");
	if (n < 0 || (size_t)n >= DUMP_CAP - d->len)
		d->over = 1;
	else
		d->len += (size_t)n;
	return (ERR_OK);
}

static void	expect(const char *name, const char *text, const char *want)
{
	static t_dump	d;
	char			ebuf[512];
	t_text			err;
	t_toml_cb		cb;
	t_err			r;

	memset(&d, 0, sizeof(d));
	ebuf[0] = '\0';
	err = (t_text){ebuf, sizeof(ebuf), 0, false};
	cb = (t_toml_cb){on_item, &d};
	r = toml_read(text, strlen(text), &cb, &err);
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

int	main(void)
{
	hw_session_begin();
	expect("B1 header is 0 for top-level values, arrays and inline tables",
		"a = 1\n"
		"t = { x = \"y\", u = { v = true } }\n"
		"arr = [\n"
		"  1,\n"
		"  [2],\n"
		"]\n",
		"1 h0 |a|- INT\n"
		"2 h0 |t|- TABLE\n"
		"2 h0 |x|t STRING\n"
		"2 h0 |u|t TABLE\n"
		"2 h0 |v|u BOOL\n"
		"3 h0 |arr|- ARRAY\n"
		"4 h0 |arr|- INT\n"
		"5 h0 |arr|- ARRAY\n"
		"5 h0 |arr|- INT\n");
	expect("B1 header is 0 before the first header, then that header's line",
		"# lead\n"
		"\n"
		"top = 1\n"
		"[srv]\n"
		"a = 1\n"
		"b = { c = 2 }\n",
		"3 h0 |top|- INT\n"
		"5 h4 srv|a|- INT\n"
		"6 h4 srv|b|- TABLE\n"
		"6 h4 srv|c|b INT\n");
	expect("B1 each [[table]] element has its own header line",
		"[[skins]]\n"
		"home = \"a\"\n"
		"skin = \"x\"\n"
		"[[skins]]\n"
		"skin = \"y\"\n"
		"keep = [\n"
		"  \"k1\",\n"
		"\n"
		"  \"k2\",\n"
		"]\n"
		"home = \"b\"\n",
		"2 h1 skins|home|- STRING\n"
		"3 h1 skins|skin|- STRING\n"
		"5 h4 skins|skin|- STRING\n"
		"6 h4 skins|keep|- ARRAY\n"
		"7 h4 skins|keep|- STRING\n"
		"9 h4 skins|keep|- STRING\n"
		"11 h4 skins|home|- STRING\n");
	expect("B1 blank and comment lines before a header don't matter",
		"[a]\n"
		"x = 1\n"
		"\n"
		"# comment\n"
		"   # indented comment\n"
		"\n"
		"[[b]]\n"
		"# right after\n"
		"\n"
		"y = 2\n"
		"[[b]]\n"
		"[c]\n"
		"z = 3\n",
		"2 h1 a|x|- INT\n"
		"10 h7 b|y|- INT\n"
		"13 h12 c|z|- INT\n");
	return (hw_done());
}
