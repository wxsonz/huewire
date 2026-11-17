/* B3: not gzip, a truncated stream, bad XML, more than PANELSVG_XML_MAX
** unpacked, a DOCTYPE or an entity declaration: ERR_BAD_INPUT, out unchanged.
** core/panelsvg/CONTRACT.md */
#include "panelsvg_test.h"

static void	expect_bad_raw(const char *label, const char *data, size_t len)
{
	t_text	work;
	t_text	out;
	t_err	err;

	work = text_init(g_pt_work_buf, sizeof(g_pt_work_buf));
	out = text_init(g_pt_out_buf, sizeof(g_pt_out_buf));
	text_put(&out, "keep");
	err = panelsvg_strip(data, len, &work, &out);
	if (err != ERR_BAD_INPUT)
		fprintf(stderr, "%s: got err=%d, want ERR_BAD_INPUT\n", label, err);
	HW_CHECK(err == ERR_BAD_INPUT, label);
	HW_CHECK(out.len == 4 && !out.full && memcmp(out.data, "keep", 5) == 0,
		"B3 out unchanged");
}

static void	expect_bad_xml(const char *label, const char *xml)
{
	size_t	in_len;

	in_len = pt_gzip(xml, strlen(xml));
	HW_CHECK(in_len > 0, "pt_gzip");
	expect_bad_raw(label, g_pt_in_buf, in_len);
}

static void	check_over_xml_max(void)
{
	size_t	big_len;
	char	*big;
	size_t	in_len;

	big_len = PANELSVG_XML_MAX + 16;
	big = malloc(big_len);
	HW_CHECK(big != NULL, "malloc big xml");
	if (big == NULL)
		return ;
	memcpy(big, "<svg>", 5);
	memset(big + 5, ' ', big_len - 11);
	memcpy(big + big_len - 6, "</svg>", 6);
	in_len = pt_gzip(big, big_len);
	free(big);
	HW_CHECK(in_len > 0 && in_len <= PANELSVG_IN_MAX, "gzip >4MiB xml");
	expect_bad_raw("B3 more than PANELSVG_XML_MAX unpacked",
		g_pt_in_buf, in_len);
}

static void	check_deep_nesting(void)
{
	char	deep[4096];
	size_t	pos;
	int		i;

	pos = 0;
	for (i = 0; i < 257; i++)
	{
		memcpy(deep + pos, "<g>", 3);
		pos += 3;
	}
	for (i = 0; i < 257; i++)
	{
		memcpy(deep + pos, "</g>", 4);
		pos += 4;
	}
	deep[pos] = '\0';
	expect_bad_xml("B3 nesting over 256 deep", deep);
}

int	main(void)
{
	size_t	n;

	hw_session_begin();
	expect_bad_raw("B3 NULL input", NULL, 20);
	expect_bad_raw("B3 empty input", "", 0);
	expect_bad_raw("B3 not gzip", "not a gzip stream at all!", 25);
	expect_bad_raw("B3 over PANELSVG_IN_MAX",
		"\x1f\x8b\x08\x00\x00\x00\x00\x00\x02\xff", PANELSVG_IN_MAX + 1);
	n = pt_gzip("<svg xmlns=\"http://www.w3.org/2000/svg\"/>", 41);
	HW_CHECK(n > 18, "valid gzip for truncation");
	expect_bad_raw("B3 truncated gzip body", g_pt_in_buf, n - 12);
	expect_bad_raw("B3 truncated gzip trailer", g_pt_in_buf, n - 2);
	g_pt_in_buf[n - 5] ^= 0xff;
	expect_bad_raw("B3 corrupt gzip CRC", g_pt_in_buf, n);
	expect_bad_xml("B3 empty XML", "");
	expect_bad_xml("B3 unclosed tag", "<svg><g></svg>");
	expect_bad_xml("B3 mismatched tag", "<svg></g>");
	expect_bad_xml("B3 two roots", "<svg/><svg/>");
	expect_bad_xml("B3 text outside root", "<svg/>trailing");
	expect_bad_xml("B3 duplicate attribute", "<svg a=\"1\" a=\"2\"/>");
	expect_bad_xml("B3 missing space between attrs", "<svg a=\"1\"b=\"2\"/>");
	expect_bad_xml("B3 unbound prefix", "<svg><p:g/></svg>");
	expect_bad_xml("B3 reserved ns0 prefix",
		"<svg xmlns:ns0=\"http://example.com\"/>");
	expect_bad_xml("B3 unknown entity ref", "<svg>&ent;</svg>");
	expect_bad_xml("B3 invalid char ref &#0;", "<svg>&#0;</svg>");
	expect_bad_xml("B3 surrogate char ref", "<svg>&#xd800;</svg>");
	expect_bad_xml("B3 invalid UTF-8 byte", "<svg>\xff</svg>");
	expect_bad_xml("B3 overlong UTF-8", "<svg>\xe0\x80\x80</svg>");
	expect_bad_xml("B3 UTF-8 surrogate", "<svg>\xed\xa0\x80</svg>");
	expect_bad_xml("B3 -- in comment", "<svg><!-- a -- b --></svg>");
	expect_bad_xml("B3 ]]> in text", "<svg>a]]>b</svg>");
	expect_bad_xml("B3 DOCTYPE refused",
		"<!DOCTYPE svg><svg xmlns=\"http://www.w3.org/2000/svg\"/>");
	expect_bad_xml("B3 ENTITY declaration refused",
		"<!DOCTYPE svg [<!ENTITY x \"y\">]><svg>&x;</svg>");
	expect_bad_xml("B3 standalone ENTITY refused",
		"<!ENTITY x \"y\"><svg/>");
	check_deep_nesting();
	check_over_xml_max();
	return (hw_done());
}
