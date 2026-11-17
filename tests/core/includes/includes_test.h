/* tests/core/includes/includes_test.h: shared fixtures and B3/B4 case table
** for core/includes tests. core/includes/CONTRACT.md */
#ifndef INCLUDES_TEST_H
# define INCLUDES_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/includes/includes.h"
# include "../../../core/text/text.h"

# define HDR "# colours by huewire (huewire uninstall removes these lines)"

typedef struct s_app_spec
{
	t_target	target;
	const char	*name;
	const char	*path;
	bool		appends_at_end;
}	t_app_spec;

typedef struct s_b3_case
{
	const char	*name;
	const char	*text;
	const char	*after_end_eol;
}	t_b3_case;

static const t_app_spec	APPS[] = {
	{TARGET_TMUX, "tmux", "/home/u/.config/tmux/huewire.conf", true},
	{TARGET_GHOSTTY, "ghostty", "/home/u/.config/ghostty/huewire.conf", true},
	{TARGET_MAKO, "mako", "/home/u/.config/mako/huewire", false},
	{TARGET_FUZZEL, "fuzzel", "/home/u/.config/fuzzel/huewire.ini", false}
};

static const t_b3_case	B3_CASES[] = {
	{"no file", NULL, ""},
	{"empty", "", ""},
	{"normal", "a=1\nb=2\n", NULL},
	{"no final newline", "a=1\nb=2", "\n"},
	{"CRLF", "a=1\r\nb=2\r\n", NULL},
	{"CRLF no final newline", "a=1\r\nb=2", "\r\n"},
	{"[main] followed by empty line", "[main]\n\nterminal=foot\n", NULL},
	{"[main] followed by empty line CRLF",
		"[main]\r\n\r\nterminal=foot\r\n", NULL},
	{"mako with criteria sections",
		"font=mono\n\n[urgency=low]\nborder-color=#111111\n\n"
		"[urgency=critical]\nborder-color=#ff0000\n", NULL},
	{"[colors] before [main]",
		"[colors]\nbackground=111111ff\n\n[main]\n\nterminal=foot\n", NULL},
	{"[colors] without [main]", "[colors]\nbackground=111111ff\n", NULL},
	{"criteria section at top", "[urgency=low]\nborder-color=#111111\n", NULL}
};

static inline void	check_bytes(const char *label, const t_text *got,
						const char *want, size_t want_len)
{
	char	msg[256];

	snprintf(msg, sizeof(msg), "%s: len %zu == %zu", label, got->len,
		want_len);
	HW_CHECK(got->len == want_len, msg);
	if (got->len == want_len && want_len > 0)
	{
		snprintf(msg, sizeof(msg), "%s: bytes match", label);
		HW_CHECK(memcmp(got->data, want, want_len) == 0, msg);
	}
	if (got->len != want_len
		|| (want_len > 0 && memcmp(got->data, want, want_len) != 0))
	{
		fprintf(stderr, "  want (%zu): [%.*s]\n  got  (%zu): [%.*s]\n",
			want_len, (int)want_len, want ? want : "",
			got->len, (int)got->len, got->data);
	}
}

#endif
