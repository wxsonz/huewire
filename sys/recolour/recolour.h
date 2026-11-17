/* sys/recolour/recolour.h: one choice onto every configured target, up
** to a tier. sys/recolour/CONTRACT.md */
#ifndef RECOLOUR_H
# define RECOLOUR_H

# include "../../core/types.h"
# include "../apply/apply.h"

/* how far a recolour goes (BRIEF.md, "Live preview") */
typedef enum e_tier
{
	TIER_LIVE = 1,
	TIER_SETTLED = 2,
	TIER_ALL = 3
}	t_tier;

t_tier	recolour_tier_of(t_target t);
t_err	recolour_run(t_tier upto, const t_schemes *s, t_apply_log *log);

#endif
