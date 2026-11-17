/* sys/recolour/recolour.c: applies schemes to the config's targets, tier
** by tier. sys/recolour/CONTRACT.md */
#include "recolour.h"

/* each target's tier (FLOW-4; BRIEF.md "Live preview") */
static const t_tier	TIERS[TARGET_COUNT] = {
	[TARGET_TMUX] = TIER_LIVE,
	[TARGET_GHOSTTY] = TIER_LIVE,
	[TARGET_MAKO] = TIER_LIVE,
	[TARGET_FUZZEL] = TIER_ALL,
	[TARGET_YAZI] = TIER_ALL,
	[TARGET_CLAUDE] = TIER_LIVE,
	[TARGET_NVIM] = TIER_LIVE,
	[TARGET_HERMES] = TIER_SETTLED,
	[TARGET_SPICETIFY] = TIER_ALL,
	[TARGET_KDE] = TIER_SETTLED,
};

t_tier	recolour_tier_of(t_target t)
{
	return (TIERS[t]);
}

/* not built yet: the task that builds sys/recolour replaces this */
t_err	recolour_run(t_tier upto, const t_schemes *s, t_apply_log *log)
{
	(void)upto;
	(void)s;
	(void)log;
	return (ERR_NOT_BUILT);
}
