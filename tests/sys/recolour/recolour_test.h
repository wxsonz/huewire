/* tests/sys/recolour/recolour_test.h: shared helpers for the sys/recolour
** tests (sys/recolour/CONTRACT.md). Schemes and logs are apply's. */
#ifndef RECOLOUR_TEST_H
# define RECOLOUR_TEST_H

# include "tests/sys/apply/apply_test.h"
# include "sys/recolour/recolour.h"

/* how many lines of out start with prefix */
static inline int	rt_lines(const char *out, const char *prefix)
{
	const char	*p;
	int			n;
	size_t		len;

	n = 0;
	len = strlen(prefix);
	for (p = out; *p != '\0'; p = strchr(p, '\n') ? strchr(p, '\n') + 1
			: p + strlen(p))
		if (strncmp(p, prefix, len) == 0)
			n++;
	return (n);
}

/* where the first line of out starting with prefix is (NULL: none) */
static inline const char	*rt_find(const char *out, const char *prefix)
{
	const char	*p;
	size_t		len;

	len = strlen(prefix);
	for (p = out; *p != '\0'; p = strchr(p, '\n') ? strchr(p, '\n') + 1
			: p + strlen(p))
		if (strncmp(p, prefix, len) == 0)
			return (p);
	return (NULL);
}

/* $XDG_CONFIG_HOME/<rel> */
static inline void	rt_cpath(char *buf, size_t cap, const char *rel)
{
	snprintf(buf, cap, "%s/%s", getenv("XDG_CONFIG_HOME"), rel);
}

#endif
