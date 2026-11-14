/* tests/core/render/render_test.h: shared helpers for core/render's tests.
** core/render/CONTRACT.md */
#ifndef RENDER_TEST_H
# define RENDER_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/render/render.h"
# include "../../../core/text/text.h"

static inline const char	*rt_err_name(t_err e)
{
	static const char	*names[] = {"ERR_OK", "ERR_NOT_BUILT",
		"ERR_BAD_INPUT", "ERR_NOT_FOUND", "ERR_NO_SPACE", "ERR_IO"};

	if ((unsigned)e < sizeof(names) / sizeof(names[0]))
		return (names[e]);
	return ("(unknown err)");
}

/* checks r->err == want; says both names when not */
# define RT_ERR(r, want, what) rt_err_at((r), (want), (what), __FILE__, __LINE__)

static inline void	rt_err_at(const t_render *r, t_err want, const char *what,
		const char *file, int line)
{
	char	msg[256];

	snprintf(msg, sizeof(msg), "%s: err is %s, want %s", what,
		rt_err_name(r->err), rt_err_name(want));
	hw_check_at(r->err == want, msg, file, line);
}

/* adds one file: path, then n bytes of data appended through core/text */
static inline void	rt_file(t_render *r, const char *path,
		const char *data, size_t n)
{
	render_file_begin(r, path);
	text_putn(&r->text, data, n);
	render_file_end(r);
}

/* the counts and buffer use, to show nothing was added */
typedef struct s_rt_snap
{
	uint32_t	nfiles;
	uint32_t	nactions;
	size_t		len;
}	t_rt_snap;

static inline t_rt_snap	rt_snap(const t_render *r)
{
	t_rt_snap	s;

	s.nfiles = r->nfiles;
	s.nactions = r->nactions;
	s.len = r->text.len;
	return (s);
}

# define RT_SAME(r, s, what) rt_same_at((r), (s), (what), __FILE__, __LINE__)

static inline void	rt_same_at(const t_render *r, t_rt_snap s,
		const char *what, const char *file, int line)
{
	char	msg[256];

	snprintf(msg, sizeof(msg), "%s: nfiles %u->%u, nactions %u->%u, "
		"text.len %zu->%zu (nothing may be added)", what, s.nfiles,
		r->nfiles, s.nactions, r->nactions, s.len, r->text.len);
	hw_check_at(r->nfiles == s.nfiles && r->nactions == s.nactions
		&& r->text.len == s.len, msg, file, line);
}

/* tries to add one of everything; afterwards nothing may have changed */
static inline void	rt_try_all(t_render *r)
{
	static const char *const	argv[] = {"tmux", "source-file"};

	render_action(r, 2, argv);
	render_file_begin(r, "/late/file");
	render_file_end(r);
	render_action(r, 1, argv);
}

#endif
