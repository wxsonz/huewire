/* B3: remove(add(x)) == x for every case across all four apps, and
** remove(x) == x when huewire's line isn't there.
** core/includes/CONTRACT.md */
#include "includes_test.h"

static void	run_b3_table(void)
{
	size_t			a;
	size_t			c;
	char			add_buf[4096];
	char			rem_buf[4096];
	char			want_buf[4096];
	char			label[128];
	t_text			added;
	t_text			removed;
	t_include_in	in;
	const char		*src;
	size_t			src_len;
	size_t			want_len;

	for (a = 0; a < sizeof(APPS) / sizeof(APPS[0]); a++)
	{
		for (c = 0; c < sizeof(B3_CASES) / sizeof(B3_CASES[0]); c++)
		{
			snprintf(label, sizeof(label), "%s / %s",
				APPS[a].name, B3_CASES[c].name);
			src = B3_CASES[c].text;
			src_len = src ? strlen(src) : 0;
			in = (t_include_in){APPS[a].target, src, src_len, APPS[a].path};
			/* 1. remove(x) == x (empty for NULL) when line is absent */
			removed = text_init(rem_buf, sizeof(rem_buf));
			HW_CHECK(includes_remove(&in, &removed) == ERR_OK, label);
			check_bytes(label, &removed, src ? src : "", src_len);
			/* 2. remove(add(x)) == x (or x + eol for end-append without NL) */
			added = text_init(add_buf, sizeof(add_buf));
			HW_CHECK(includes_add(&in, &added) == ERR_OK, label);
			in.text = added.data;
			in.len = added.len;
			HW_CHECK(includes_has(&in), label);
			removed = text_init(rem_buf, sizeof(rem_buf));
			HW_CHECK(includes_remove(&in, &removed) == ERR_OK, label);
			want_len = 0;
			if (src_len > 0)
			{
				memcpy(want_buf, src, src_len);
				want_len = src_len;
				if (APPS[a].appends_at_end && B3_CASES[c].after_end_eol != NULL)
				{
					size_t	el;

					el = strlen(B3_CASES[c].after_end_eol);
					memcpy(want_buf + want_len, B3_CASES[c].after_end_eol, el);
					want_len += el;
				}
			}
			check_bytes(label, &removed, want_buf, want_len);
			in.text = removed.data;
			in.len = removed.len;
			HW_CHECK(!includes_has(&in), label);
		}
	}
}

static void	run_extra_remove_cases(void)
{
	char			buf[1024];
	t_text			out;
	t_include_in	in;
	const char		*txt;

	/* 1. commented copy and wrong-section copy are untouched */
	txt = "[colors]\n" HDR "\ninclude=/p\n[main]\n# include=/p\n";
	in = (t_include_in){TARGET_FUZZEL, txt, strlen(txt), "/p"};
	out = text_init(buf, sizeof(buf));
	HW_CHECK(includes_remove(&in, &out) == ERR_OK, "fuzzel keep non-active");
	check_bytes("fuzzel keep non-active", &out, txt, strlen(txt));
	/* 2. include line without huewire comment keeps preceding user line */
	txt = "[main]\ninclude=/p\nfont=mono\n";
	in = (t_include_in){TARGET_FUZZEL, txt, strlen(txt), "/p"};
	out = text_init(buf, sizeof(buf));
	HW_CHECK(includes_remove(&in, &out) == ERR_OK, "no comment keeps [main]");
	check_bytes("no comment keeps [main]", &out, "[main]\nfont=mono\n", 17);
	/* 3. orphan huewire comment without include line is kept */
	txt = HDR "\nfont=mono\n";
	in = (t_include_in){TARGET_MAKO, txt, strlen(txt), "/p"};
	out = text_init(buf, sizeof(buf));
	HW_CHECK(includes_remove(&in, &out) == ERR_OK, "orphan comment kept");
	check_bytes("orphan comment kept", &out, txt, strlen(txt));
	/* 4. errors: bad target and full out */
	in = (t_include_in){TARGET_YAZI, txt, strlen(txt), "/p"};
	HW_CHECK(includes_remove(&in, &out) == ERR_BAD_INPUT, "bad target");
	out = text_init(buf, 4);
	in = (t_include_in){TARGET_TMUX, "abcdef\n", 7, "/p"};
	HW_CHECK(includes_remove(&in, &out) == ERR_NO_SPACE, "small out");
}

int	main(void)
{
	hw_session_begin();
	run_b3_table();
	run_extra_remove_cases();
	return (hw_done());
}
