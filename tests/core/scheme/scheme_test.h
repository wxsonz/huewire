/* tests/core/scheme/scheme_test.h: shared by the core/scheme tests (not a
** test). Stops with "not built" while core/scheme is still a stub, finds
** the golden files next to the tests, and writes a scheme's JSON. */
#ifndef SCHEME_TEST_H
# define SCHEME_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/scheme/scheme.h"
# include "../../../core/text/text.h"
# include "../../../core/theme/theme.h"

# define ST_JSON_CAP 65536

static const char	*g_st_accent[ACCENT_COUNT] __attribute__((unused)) = {
	"red", "green", "yellow", "blue", "magenta", "cyan"
};

/* exits 1 with "not built" when scheme_build is still the stub */
static inline void	st_need_built(void)
{
	static t_raw	raw;
	static t_scheme	out;
	t_err			err;

	memset(&raw, 0, sizeof(raw));
	err = scheme_build(&raw, ACCENT_BLUE, &out);
	if (err == ERR_NOT_BUILT)
	{
		fprintf(stderr, "FAIL: core/scheme not built: scheme_build gave"
			" ERR_NOT_BUILT\n");
		exit(1);
	}
}

/* path of a file next to this test: dir of __FILE__ + name */
static inline void	st_path(char *out, size_t cap, const char *file,
	const char *name)
{
	const char	*slash;
	int			n;

	slash = strrchr(file, '/');
	n = slash ? (int)(slash - file) : 1;
	snprintf(out, cap, "%.*s/%s", n, slash ? file : ".", name);
}

/* the JSON of s into buf (cap bytes); 0 when it didn't fit */
static inline int	st_json(const t_schemes *s, char *buf, size_t cap,
	size_t *len)
{
	t_text	t;

	t = text_init(buf, cap);
	scheme_json(s, &t);
	*len = t.len;
	if (t.full)
	{
		fprintf(stderr, "FAIL: scheme_json set full in a %zu-byte buffer"
			" (len %zu)%s\n", cap, t.len,
			t.len == 0 ? ": core/scheme not built" : "");
		return (0);
	}
	return (1);
}

#endif
