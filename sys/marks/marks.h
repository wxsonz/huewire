/* sys/marks/marks.h: favourites, recent and hidden themes, kept between
** runs; the browse order puts them first (or leaves them out).
** sys/marks/CONTRACT.md */
#ifndef MARKS_H
# define MARKS_H

# include "../../core/types.h"

# define MARKS_MAX 256
# define MARKS_RECENT 10

/* what a theme is to the user; FAV wins over RECENT */
typedef enum e_mark
{
	MARK_NONE,
	MARK_FAV,
	MARK_RECENT,
	MARK_HIDDEN
}	t_mark;

/* one change a user makes (`fav`, `unfav`, `hide`, `unhide`) */
typedef enum e_mark_op
{
	MARK_OP_FAV,
	MARK_OP_UNFAV,
	MARK_OP_HIDE,
	MARK_OP_UNHIDE
}	t_mark_op;

/* recent: newest first */
typedef struct s_marks
{
	uint32_t	nfav;
	char		fav[MARKS_MAX][NAME_MAX_LEN];
	uint32_t	nrecent;
	char		recent[MARKS_RECENT][NAME_MAX_LEN];
	uint32_t	nhidden;
	char		hidden[MARKS_MAX][NAME_MAX_LEN];
}	t_marks;

t_err	marks_load(t_marks *out);
t_err	marks_save(const t_marks *m);
t_err	marks_apply(t_marks *m, t_mark_op op, const char *name);
t_err	marks_seen(t_marks *m, const char *name);
t_mark	marks_of(const t_marks *m, const char *name);

#endif
