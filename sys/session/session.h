/* sys/session/session.h: one browse in the window: every theme, a preview
** of one, then keep it or go back. sys/session/CONTRACT.md */
#ifndef SESSION_H
# define SESSION_H

# include "../../core/types.h"
# include "../apply/apply.h"
# include "../browse/browse.h"
# include "../recolour/recolour.h"

/* what the window browses; malloc'd inside browse: session_close it */
typedef struct s_session
{
	t_browse	browse;
	t_accent	accent;
	t_choice	start;
	uint32_t	start_index;
}	t_session;

t_err	session_open(t_session *out, t_apply_log *log);
void	session_close(t_session *s);
t_err	session_preview(const t_session *s, uint32_t i, t_tier upto,
			t_apply_log *log);
t_err	session_commit(const t_session *s, uint32_t i, t_apply_log *log);
t_err	session_cancel(const t_session *s, t_apply_log *log);
t_err	session_mark(t_session *s, uint32_t i, t_mark_op op);

#endif
