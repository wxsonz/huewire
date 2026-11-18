/* sys/browse/browse.h: every theme in browse order, and a theme's
** neighbour in it. sys/browse/CONTRACT.md */
#ifndef BROWSE_H
# define BROWSE_H

# include "../../core/types.h"
# include "../../core/catalog/catalog.h"
# include "../marks/marks.h"

/* one theme as the browser shows it */
typedef struct s_entry
{
	t_item	item;
	t_rgb	fg;
	t_rgb	ansi[ANSI_COUNT];
	t_mark	mark;
}	t_entry;

/* every theme, built and in order; malloc'd, browse_free it */
typedef struct s_browse
{
	char		*names;
	t_entry		*entry;
	uint32_t	count;
	uint32_t	skipped;
	uint32_t	hidden;
}	t_browse;

t_err		browse_build(t_accent accent, t_browse *out);
t_err		browse_build_all(t_accent accent, t_browse *out);
void		browse_free(t_browse *b);
uint32_t	browse_find(const t_browse *b, const char *name);
uint32_t	browse_step(const t_browse *b, const char *name, int step);

#endif
