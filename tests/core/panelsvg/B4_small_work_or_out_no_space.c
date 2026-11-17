/* B4: work or out too small: ERR_NO_SPACE, out unchanged.
** core/panelsvg/CONTRACT.md */
#include "panelsvg_test.h"

static void	expect_no_space(const char *label, size_t in_len,
			t_text *work, t_text *out)
{
	t_err	err;

	err = panelsvg_strip(g_pt_in_buf, in_len, work, out);
	if (err != ERR_NO_SPACE)
		fprintf(stderr, "%s: got err=%d, want ERR_NO_SPACE\n", label, err);
	HW_CHECK(err == ERR_NO_SPACE, label);
}

int	main(void)
{
	static const char	SVG[] =
		"<svg xmlns=\"http://www.w3.org/2000/svg\">"
		"<g id=\"shadow-a\"/><rect id=\"keep\" width=\"10\" height=\"10\"/>"
		"</svg>";
	size_t				in_len;
	size_t				full_len;
	t_text				work;
	t_text				out;
	t_err				err;

	hw_session_begin();
	in_len = pt_gzip(SVG, strlen(SVG));
	HW_CHECK(in_len > 0, "pt_gzip");
	/* 1. reference run with enough space */
	work = text_init(g_pt_work_buf, sizeof(g_pt_work_buf));
	out = text_init(g_pt_want_buf, sizeof(g_pt_want_buf));
	err = panelsvg_strip(g_pt_in_buf, in_len, &work, &out);
	HW_CHECK(err == ERR_OK && out.len > 20, "reference strip succeeds");
	full_len = out.len;
	/* 2. work too small at each stage */
	out = text_init(g_pt_out_buf, sizeof(g_pt_out_buf));
	text_put(&out, "stay");
	expect_no_space("B4 NULL work", in_len, NULL, &out);
	work = text_init(g_pt_work_buf, 16);
	expect_no_space("B4 work smaller than t_svg", in_len, &work, &out);
	work = text_init(g_pt_work_buf, 20000);
	expect_no_space("B4 work too small for inflate window", in_len, &work,
		&out);
	work = text_init(g_pt_work_buf, 54950);
	expect_no_space("B4 work too small for tree/serialise", in_len, &work,
		&out);
	work = text_init(g_pt_work_buf, 60000);
	expect_no_space("B4 work too small for deflate", in_len, &work, &out);
	HW_CHECK(out.len == 4 && !out.full && memcmp(out.data, "stay", 5) == 0,
		"B4 out unchanged when work is too small");
	/* 3. out too small (including 1 byte short of exact fit) */
	work = text_init(g_pt_work_buf, sizeof(g_pt_work_buf));
	expect_no_space("B4 NULL out", in_len, &work, NULL);
	out = text_init(g_pt_out_buf, 10);
	text_put(&out, "stay");
	expect_no_space("B4 out smaller than gzip header+trailer", in_len,
		&work, &out);
	HW_CHECK(out.len == 4 && !out.full && memcmp(out.data, "stay", 5) == 0,
		"B4 out unchanged when < 20 bytes left");
	out = text_init(g_pt_out_buf, 4 + full_len);
	text_put(&out, "stay");
	expect_no_space("B4 out 1 byte too small for deflate", in_len,
		&work, &out);
	HW_CHECK(out.len == 4 && !out.full && memcmp(out.data, "stay", 5) == 0,
		"B4 out unchanged when deflate overflows by 1 byte");
	/* 4. exact fit in out (4 + full_len + 1 for NUL) succeeds */
	out = text_init(g_pt_out_buf, 4 + full_len + 1);
	text_put(&out, "stay");
	err = panelsvg_strip(g_pt_in_buf, in_len, &work, &out);
	HW_CHECK(err == ERR_OK && out.len == 4 + full_len && !out.full
		&& memcmp(out.data + 4, g_pt_want_buf, full_len) == 0,
		"B4 exact fit in out succeeds");
	return (hw_done());
}
