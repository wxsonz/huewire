/* sys/apply/apply.h: render one target, write what changed, reload.
** sys/apply/CONTRACT.md */
#ifndef APPLY_H
# define APPLY_H

# include "../../core/types.h"

/* what a run did: lines for stdout, one line for stderr */
typedef struct s_apply_log
{
	t_text	out;
	t_text	err;
	bool	reload_failed;
}	t_apply_log;

bool		apply_target_named(const char *name, t_target *out);
const char	*apply_target_name(t_target t);
t_err		apply_run(t_target t, const t_schemes *s, t_apply_log *log);
t_err		apply_live(t_target t, const t_schemes *s, t_apply_log *log);
t_err		apply_paths(t_target t, const t_schemes *s, t_text *paths);

#endif
