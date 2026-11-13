/* B5: when out of scheme_json is too small, out->full is set (core/text's
** B2: what fits is kept, NUL-terminated within cap, nothing written past
** it). Exactly enough room (len + 1) is not too small.
** core/scheme/CONTRACT.md */
#include "scheme_test.h"

#define CANARY 'Z'

static char		g_full[ST_JSON_CAP];
static char		g_buf[ST_JSON_CAP + 1];
static t_schemes	g_s;
static t_raw		g_raw;

static void	b5_cap(size_t cap, size_t len, bool want_full)
{
	t_text	t;
	size_t	keep;
	char	msg[128];

	memset(g_buf, 'X', sizeof(g_buf));
	g_buf[cap] = CANARY;
	t = text_init(g_buf, cap);
	scheme_json(&g_s, &t);
	keep = want_full ? cap - 1 : len;
	snprintf(msg, sizeof(msg), "B5 cap %zu: full is %s", cap,
		want_full ? "set" : "not set");
	HW_CHECK(t.full == want_full, msg);
	snprintf(msg, sizeof(msg), "B5 cap %zu: keeps the first %zu bytes", cap,
		keep);
	HW_CHECK(t.len == keep && memcmp(g_buf, g_full, keep) == 0
		&& g_buf[keep] == '\0', msg);
	snprintf(msg, sizeof(msg), "B5 cap %zu: nothing written past cap", cap);
	HW_CHECK(g_buf[cap] == CANARY, msg);
}

int	main(void)
{
	size_t	len;

	hw_session_begin();
	st_need_built();
	memset(&g_raw, 0, sizeof(g_raw));
	snprintf(g_raw.name, sizeof(g_raw.name), "B5");
	snprintf(g_raw.source, sizeof(g_raw.source), "/nonexistent/B5");
	g_s.count = 1;
	g_s.side[0] = SIDE_SINGLE;
	HW_CHECK(scheme_build(&g_raw, ACCENT_BLUE, &g_s.scheme[0]) == ERR_OK,
		"B5 scheme_build ERR_OK");
	if (!st_json(&g_s, g_full, sizeof(g_full), &len))
		return (HW_CHECK(0, "B5 the JSON fits a big buffer"), hw_done());
	b5_cap(1, len, true);
	b5_cap(2, len, true);
	b5_cap(len / 2, len, true);
	b5_cap(len, len, true);
	b5_cap(len + 1, len, false);
	b5_cap(len + 64, len, false);
	g_s.count = 2;
	g_s.side[0] = SIDE_LIGHT;
	g_s.side[1] = SIDE_DARK;
	g_s.scheme[1] = g_s.scheme[0];
	if (!st_json(&g_s, g_full, sizeof(g_full), &len))
		return (HW_CHECK(0, "B5 the pair fits a big buffer"), hw_done());
	b5_cap(len / 2, len, true);
	b5_cap(len, len, true);
	b5_cap(len + 1, len, false);
	return (hw_done());
}
