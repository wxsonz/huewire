/* core/hermes/hermes_scan.h: gcs's hermes regexes by hand: the colour
** blocks of a skin, and the key: value pairs inside them.
** core/hermes/CONTRACT.md */
#ifndef HERMES_SCAN_H
# define HERMES_SCAN_H

# include "../types.h"

/* a piece of text; p is not NUL-terminated, it is n bytes long */
typedef struct s_hspan
{
	const char	*p;
	size_t		n;
}	t_hspan;

/* one key and its value, both inside the text that was scanned */
typedef struct s_hpair
{
	t_hspan	key;
	t_hspan	val;
}	t_hpair;

/* the offset just past the line that starts at `at` */
size_t	hermes_line_end(const t_hspan *text, size_t at);

/* the length of `name:\n` when the line at `at` is that; else 0 */
size_t	hermes_header_len(const t_hspan *text, size_t at, const char *name);

/* the length of the indented lines that start at `at` */
size_t	hermes_body_len(const t_hspan *text, size_t at);

/* gcs's re.search(rf"(?m)^{name}:(\n|$)", text) */
bool	hermes_has_header(const t_hspan *text, const char *name);

/* gcs's _blocks: the body of the first `name:\n` block, when there is one */
bool	hermes_first_block(const t_hspan *text, const char *name,
			t_hspan *body);

/* gcs's _blocks findall: the next pair at or after *pos; *pos moves past
** it. false when there is none */
bool	hermes_next_pair(const t_hspan *s, size_t *pos, t_hpair *pair);

#endif
