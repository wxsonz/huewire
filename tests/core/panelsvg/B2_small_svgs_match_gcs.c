/* B2: small SVGs built in the test (namespaces with prefixes, &amp; &lt;
** &quot; and \n in attributes and text, comments, a processing instruction,
** a shadow- id inside <defs> and outside, nested shadows, an empty element,
** a tail text after a removed element) each equal gcs's bytes.
** core/panelsvg/CONTRACT.md */
#include "panelsvg_test.h"

static void	check_svg(const char *label, const char *xml)
{
	char	path[PATH_MAX_LEN];
	size_t	in_len;
	size_t	want_len;
	FILE	*f;
	t_text	work;
	t_text	out;
	t_err	err;
	int		st;

	in_len = pt_gzip(xml, strlen(xml));
	HW_CHECK(in_len > 0, "pt_gzip");
	snprintf(path, sizeof(path), "%s/case.svgz", getenv("HOME"));
	f = fopen(path, "wb");
	HW_CHECK(f != NULL, "fopen case.svgz");
	if (f == NULL)
		return ;
	fwrite(g_pt_in_buf, 1, in_len, f);
	fclose(f);
	st = pt_gcs_strip(path, &want_len);
	if (st == 77)
		hw_skip("gcs_ref.py: no gcs (HW_GCS)");
	HW_CHECK(st == 0 && want_len > 0, label);
	work = text_init(g_pt_work_buf, sizeof(g_pt_work_buf));
	out = text_init(g_pt_out_buf, sizeof(g_pt_out_buf));
	err = panelsvg_strip(g_pt_in_buf, in_len, &work, &out);
	HW_CHECK(err == ERR_OK, label);
	HW_CHECK(pt_same_bytes(label, out.data, out.len,
			g_pt_want_buf, want_len), label);
}

int	main(void)
{
	pt_setup_env();
	hw_session_begin();
	check_svg("B2 namespaces with prefixes and default svg ns",
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		"<svg xmlns:xlink=\"http://www.w3.org/1999/xlink\""
		" xmlns:inkscape=\"http://www.inkscape.org/namespaces/inkscape\""
		" xmlns=\"http://www.w3.org/2000/svg\""
		" xmlns:svg=\"http://www.w3.org/2000/svg\""
		" width=\"10\" height=\"20\" inkscape:label=\"panel\">"
		"<use xlink:href=\"#r\" id=\"u\"/></svg>");
	check_svg("B2 escapes &amp; &lt; &quot; and \\n in attributes and text",
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"<text a=\"x &amp; &lt; &gt; &quot; &apos; \n\r\t &#10;&#13;&#9; z\">"
		"hello &amp; &lt; &gt; &quot; &apos;\nline2 &#x26; <![CDATA[<raw>&]]>"
		"</text></svg>");
	check_svg("B2 comments and processing instructions dropped",
		"<?xml version=\"1.0\"?>\n"
		"<!-- top comment -->\n"
		"<?xml-stylesheet type=\"text/css\" href=\"a.css\"?>\n"
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"pre<!-- mid -->post<?pi data?>"
		"<g id=\"keep\"><!-- inside --></g>"
		"</svg><!-- after -->");
	check_svg("B2 shadow-* inside defs kept, outside removed, nested shadows",
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"<defs id=\"d1\">"
		"<linearGradient id=\"shadow-grad\"/>"
		"<g id=\"shadow-group\"><rect id=\"shadow-nested-in-defs\"/></g>"
		"</defs>"
		"<g id=\"shadow-top\"><rect id=\"child-of-shadow\"/></g>"
		"<g id=\"normal\"><rect id=\"shadow-inner\"/><rect id=\"stay\"/></g>"
		"</svg>");
	check_svg("B2 empty elements and tail text after removed element",
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"lead<g id=\"empty1\"></g>mid"
		"<g id=\"shadow-gone\">inner</g>tail_dropped<!-- c -->more_dropped"
		"<g id=\"empty2\" a=\"1\"/>tail_kept"
		"</svg>");
	check_svg("B2 unmapped default namespace gets ns prefix",
		"<svg xmlns=\"http://www.w3.org/2000/svg\" xml:space=\"preserve\">"
		"<foreign xmlns=\"http://example.com/ns\"><item/></foreign>"
		"</svg>");
	check_svg("B2 UTF-8 BOM, multi-byte UTF-8 and char refs",
		"\xef\xbb\xbf<svg xmlns=\"http://www.w3.org/2000/svg\""
		" title=\"caf\xc3\xa9 \xe2\x82\xac \xf0\x9f\x8e\xa8 &#233; &#x20ac;\">"
		"text \xc3\xa9 \xe2\x82\xac \xf0\x9f\x8e\xa8 &#128512;</svg>");
	return (hw_done());
}
