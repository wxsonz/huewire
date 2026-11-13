/* tests/core/theme/theme_test.h: what the theme tests share: parsing a
** string, and checking one slot or palette entry. core/theme/CONTRACT.md */
#ifndef THEME_TEST_H
# define THEME_TEST_H

# include "../../lib/hwtest.h"
# include "../../../core/theme/theme.h"

/* a t_raw with nothing set and a name and source the parser must keep */
static inline void	tt_fresh(t_raw *raw)
{
	memset(raw, 0, sizeof(*raw));
	snprintf(raw->name, sizeof(raw->name), "keep-name");
	snprintf(raw->source, sizeof(raw->source), "keep-source");
}

/* theme_parse of a C string into a fresh t_raw; a stub says "not built" */
static inline t_err	tt_parse(const char *text, t_raw *raw)
{
	t_err	rc;

	tt_fresh(raw);
	rc = theme_parse(text, strlen(text), raw);
	if (rc == ERR_NOT_BUILT)
		fprintf(stderr, "theme_parse: not built (ERR_NOT_BUILT)\n");
	return (rc);
}

static inline int	tt_rgb_is(t_rgb c, unsigned hex)
{
	return (c.r == ((hex >> 16) & 0xff) && c.g == ((hex >> 8) & 0xff)
		&& c.b == (hex & 0xff));
}

/* how many slots and palette entries are set */
static inline int	tt_count_set(const t_raw *raw)
{
	int	n;
	int	i;

	n = 0;
	for (i = 0; i < SLOT_COUNT; i++)
		n += raw->has_slot[i];
	for (i = 0; i < ANSI_COUNT; i++)
		n += raw->has_ansi[i];
	return (n);
}

static inline int	tt_kept_name(const t_raw *raw)
{
	return (strcmp(raw->name, "keep-name") == 0
		&& strcmp(raw->source, "keep-source") == 0);
}

# define TT_SLOT(raw, s, hex, msg) \
	HW_CHECK((raw)->has_slot[(s)] && tt_rgb_is((raw)->slot[(s)], (hex)), msg)
# define TT_ANSI(raw, n, hex, msg) \
	HW_CHECK((raw)->has_ansi[(n)] && tt_rgb_is((raw)->ansi[(n)], (hex)), msg)

#endif
