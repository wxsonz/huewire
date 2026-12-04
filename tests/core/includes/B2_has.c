/* B2: includes_has matches whole lines (spaces ignored), outside comments
** and in the app's section; add when has returns out = in.
** core/includes/CONTRACT.md */
#include "includes_test.h"

typedef struct s_has_case
{
	const char	*name;
	t_target	target;
	const char	*text;
	bool		want;
}	t_has_case;

static const t_has_case	HAS_CASES[] = {
	{"tmux no file", TARGET_TMUX, NULL, false},
	{"tmux empty", TARGET_TMUX, "", false},
	{"tmux exact", TARGET_TMUX, "source-file -q /p\n", true},
	{"tmux spaces around", TARGET_TMUX, "  \tsource-file -q /p \t\n", true},
	{"tmux commented out", TARGET_TMUX, "# source-file -q /p\n", false},
	{"tmux trailing comment", TARGET_TMUX,
		"source-file -q /p # comment\n", false},
	{"tmux prefix substring", TARGET_TMUX, "source-file -q /p2\n", false},
	{"ghostty exact", TARGET_GHOSTTY, "config-file = ?/p\n", true},
	{"ghostty spaces around", TARGET_GHOSTTY, "  config-file = ?/p  ", true},
	{"ghostty commented", TARGET_GHOSTTY, "# config-file = ?/p\n", false},
	{"ghostty substring", TARGET_GHOSTTY, "config-file = ?/p.bak\n", false},
	{"mako global scope", TARGET_MAKO, "font=mono\ninclude=/p\n", true},
	{"mako spaces around", TARGET_MAKO, "\t include=/p \n", true},
	{"mako after criteria section", TARGET_MAKO,
		"font=mono\n[urgency=low]\ninclude=/p\n", false},
	{"mako commented", TARGET_MAKO, "# include=/p\n", false},
	{"fuzzel before any header", TARGET_FUZZEL, "include=/p\n", true},
	{"fuzzel in [main]", TARGET_FUZZEL,
		"[colors]\na=1\n[main]\n  include=/p  \n", true},
	{"fuzzel in [colors] only", TARGET_FUZZEL,
		"[colors]\ninclude=/p\n[main]\nfont=mono\n", false},
	{"fuzzel commented in [main]", TARGET_FUZZEL,
		"[main]\n# include=/p\n", false},
	{"fuzzel substring in [main]", TARGET_FUZZEL,
		"[main]\ninclude=/p.other\n", false},
	{"sway exact", TARGET_SWAY, "bar {\n}\ninclude /p\n", true},
	{"sway after a criteria line", TARGET_SWAY,
		"[app_id=\"x\"] floating enable\ninclude /p\n", true},
	{"sway commented", TARGET_SWAY, "# include /p\n", false},
	{"sway another include", TARGET_SWAY, "include /etc/sway/config.d/*\n",
		false}
};

int	main(void)
{
	size_t			i;
	size_t			n;
	char			buf[1024];
	t_text			out;
	t_include_in	in;

	hw_session_begin();
	n = sizeof(HAS_CASES) / sizeof(HAS_CASES[0]);
	for (i = 0; i < n; i++)
	{
		in = (t_include_in){
			.target = HAS_CASES[i].target,
			.text = HAS_CASES[i].text,
			.len = HAS_CASES[i].text ? strlen(HAS_CASES[i].text) : 0,
			.path = "/p"
		};
		HW_CHECK(includes_has(&in) == HAS_CASES[i].want, HAS_CASES[i].name);
		if (HAS_CASES[i].want)
		{
			out = text_init(buf, sizeof(buf));
			HW_CHECK(includes_add(&in, &out) == ERR_OK, HAS_CASES[i].name);
			check_bytes(HAS_CASES[i].name, &out, in.text, in.len);
		}
	}
	in = (t_include_in){TARGET_YAZI, "include=/p\n", 11, "/p"};
	HW_CHECK(!includes_has(&in), "unsupported target returns false");
	in = (t_include_in){TARGET_MAKO, "include=/p\n", 11, ""};
	HW_CHECK(!includes_has(&in), "empty path returns false");
	return (hw_done());
}
