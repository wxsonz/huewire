/* B1: add places each app's comment + include line where its rule says,
** handles no file, empty, missing final newline, CRLF, bad target, full out.
** core/includes/CONTRACT.md */
#include "includes_test.h"

typedef struct s_b1_case
{
	const char	*name;
	t_target	target;
	const char	*path;
	const char	*in;
	const char	*want;
}	t_b1_case;

static const t_b1_case	B1_CASES[] = {
	{
		"tmux no file", TARGET_TMUX, "/p/huewire.conf", NULL,
		HDR "\nsource-file -q /p/huewire.conf\n"
	},
	{
		"tmux empty", TARGET_TMUX, "/p/huewire.conf", "",
		HDR "\nsource-file -q /p/huewire.conf\n"
	},
	{
		"tmux no final newline", TARGET_TMUX, "/p/huewire.conf",
		"set -g mouse on",
		"set -g mouse on\n" HDR "\nsource-file -q /p/huewire.conf\n"
	},
	{
		"tmux crlf", TARGET_TMUX, "/p/huewire.conf",
		"set -g mouse on\r\n",
		"set -g mouse on\r\n" HDR "\r\nsource-file -q /p/huewire.conf\r\n"
	},
	{
		"ghostty no file", TARGET_GHOSTTY, "/p/huewire.conf", NULL,
		HDR "\nconfig-file = ?/p/huewire.conf\n"
	},
	{
		"ghostty no final newline", TARGET_GHOSTTY, "/p/huewire.conf",
		"font-size = 12",
		"font-size = 12\n" HDR "\nconfig-file = ?/p/huewire.conf\n"
	},
	{
		"sway at the end, after the config's own include", TARGET_SWAY,
		"/p/huewire.conf", "include /etc/sway/config.d/*\n",
		"include /etc/sway/config.d/*\n" HDR "\ninclude /p/huewire.conf\n"
	},
	{
		"mako no file", TARGET_MAKO, "/p/huewire", NULL,
		HDR "\ninclude=/p/huewire\n\n"
	},
	{
		"mako prepends before config and criteria", TARGET_MAKO, "/p/huewire",
		"font=mono\n[urgency=low]\nborder-color=#111\n",
		HDR "\ninclude=/p/huewire\n\nfont=mono\n"
		"[urgency=low]\nborder-color=#111\n"
	},
	{
		"mako crlf", TARGET_MAKO, "/p/huewire",
		"font=mono\r\n",
		HDR "\r\ninclude=/p/huewire\r\n\r\nfont=mono\r\n"
	},
	{
		"fuzzel no file", TARGET_FUZZEL, "/p/huewire.ini", NULL,
		HDR "\ninclude=/p/huewire.ini\n"
	},
	{
		"fuzzel after [main] keeping blank line", TARGET_FUZZEL,
		"/p/huewire.ini",
		"[main]\n\nterminal=foot\n",
		"[main]\n" HDR "\ninclude=/p/huewire.ini\n\nterminal=foot\n"
	},
	{
		"fuzzel after [main] with trailing spaces", TARGET_FUZZEL,
		"/p/huewire.ini",
		"[main]  \t\nterminal=foot\n",
		"[main]  \t\n" HDR "\ninclude=/p/huewire.ini\nterminal=foot\n"
	},
	{
		"fuzzel without [main] goes on top", TARGET_FUZZEL,
		"/p/huewire.ini",
		"[colors]\nbackground=111111ff\n",
		HDR "\ninclude=/p/huewire.ini\n[colors]\nbackground=111111ff\n"
	},
	{
		"fuzzel [main] with no newline", TARGET_FUZZEL,
		"/p/huewire.ini",
		"[main]",
		"[main]\n" HDR "\ninclude=/p/huewire.ini\n"
	}
};

static void	test_cases(void)
{
	size_t			i;
	size_t			n;
	char			buf[2048];
	t_text			out;
	t_include_in	in;
	t_err			err;

	n = sizeof(B1_CASES) / sizeof(B1_CASES[0]);
	for (i = 0; i < n; i++)
	{
		out = text_init(buf, sizeof(buf));
		in = (t_include_in){
			.target = B1_CASES[i].target,
			.text = B1_CASES[i].in,
			.len = B1_CASES[i].in ? strlen(B1_CASES[i].in) : 0,
			.path = B1_CASES[i].path
		};
		err = includes_add(&in, &out);
		HW_CHECK(err == ERR_OK, B1_CASES[i].name);
		HW_CHECK(!out.full, B1_CASES[i].name);
		check_bytes(B1_CASES[i].name, &out, B1_CASES[i].want,
			strlen(B1_CASES[i].want));
	}
}

static void	test_errors(void)
{
	static const t_target	BAD_TARGETS[] = {
		TARGET_YAZI, TARGET_CLAUDE, TARGET_NVIM, TARGET_HERMES,
		TARGET_SPICETIFY, TARGET_KDE, TARGET_COUNT
	};
	size_t					i;
	char					buf[64];
	t_text					out;
	t_include_in			in;

	for (i = 0; i < sizeof(BAD_TARGETS) / sizeof(BAD_TARGETS[0]); i++)
	{
		out = text_init(buf, sizeof(buf));
		memcpy(buf, "keep", 5);
		in = (t_include_in){BAD_TARGETS[i], "a\n", 2, "/p"};
		HW_CHECK(includes_add(&in, &out) == ERR_BAD_INPUT,
			"unsupported target rejected");
		HW_CHECK(memcmp(buf, "keep", 5) == 0,
			"bad target leaves out alone");
	}
	out = text_init(buf, sizeof(buf));
	in = (t_include_in){TARGET_TMUX, "a\n", 2, NULL};
	HW_CHECK(includes_add(&in, &out) == ERR_BAD_INPUT, "NULL path rejected");
	in = (t_include_in){TARGET_TMUX, "a\n", 2, ""};
	HW_CHECK(includes_add(&in, &out) == ERR_BAD_INPUT, "empty path rejected");
	in = (t_include_in){TARGET_TMUX, NULL, 5, "/p"};
	HW_CHECK(includes_add(&in, &out) == ERR_BAD_INPUT,
		"NULL text with nonzero len rejected");
	out = text_init(buf, 10);
	in = (t_include_in){TARGET_TMUX, "a\n", 2, "/p/huewire.conf"};
	HW_CHECK(includes_add(&in, &out) == ERR_NO_SPACE,
		"small out returns ERR_NO_SPACE");
}

int	main(void)
{
	hw_session_begin();
	test_cases();
	test_errors();
	return (hw_done());
}
