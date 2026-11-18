/* sys/browse/browse.c: every theme in browse order, and a theme's
** neighbour in it. sys/browse/CONTRACT.md */
#include "browse.h"
#include "../../core/scheme/scheme.h"
#include "../../core/text/text.h"
#include "../library/library.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

/* 1 MiB: room for every listed theme name, each NUL-terminated */
#define BROWSE_NAMES_CAP 1048576u

/* what browse keeps beside each t_item while catalog_sort runs */
typedef struct s_detail
{
	const char	*name;
	t_rgb		fg;
	t_rgb		ansi[ANSI_COUNT];
}	t_detail;

/* B1: load name and build its scheme into item and detail; false when it
** doesn't load or build (B1 skips and counts it) */
static bool	entry_add(t_item *item, t_detail *detail, const char *name,
	t_accent accent)
{
	t_raw		raw;
	t_scheme	scheme;

	if (library_load(name, &raw) != ERR_OK
		|| scheme_build(&raw, accent, &scheme) != ERR_OK)
		return (false);
	item->name = name;
	item->bg = scheme.role[ROLE_BG];
	item->is_dark = scheme.is_dark;
	item->tint = TINT_WARM;
	item->hue_deg = 0.0;
	detail->name = name;
	detail->fg = scheme.role[ROLE_FG];
	memcpy(detail->ansi, scheme.ansi, sizeof(detail->ansi));
	return (true);
}

/* the detail for name (details are in names-buffer offset order, because
** browse_build walks names forward) */
static const t_detail	*detail_find(const t_detail *details, uint32_t count,
	const char *name)
{
	uint32_t	lo;
	uint32_t	hi;
	uint32_t	mid;

	lo = 0;
	hi = count;
	while (lo < hi)
	{
		mid = lo + (hi - lo) / 2;
		if (details[mid].name == name)
			return (&details[mid]);
		if (name < details[mid].name)
			hi = mid;
		else
			lo = mid + 1;
	}
	assert(0 && "browse: sorted item missing from details");
	return (NULL);
}

/* pack sorted items and their details into a freshly allocated entry array;
** NULL when malloc fails */
static t_entry	*entries_place(const t_item *items, const t_detail *details,
	uint32_t count)
{
	t_entry			*entry;
	uint32_t		i;
	const t_detail	*d;

	entry = malloc((size_t)count * sizeof(*entry));
	if (entry == NULL)
		return (NULL);
	for (i = 0; i < count; i++)
	{
		d = detail_find(details, count, items[i].name);
		entry[i].item = items[i];
		entry[i].fg = d->fg;
		memcpy(entry[i].ansi, d->ansi, sizeof(entry[i].ansi));
	}
	return (entry);
}

t_err	browse_build(t_accent accent, t_browse *out)
{
	char		*names_buf;
	uint32_t	n;
	t_item		*items;
	t_detail	*details;
	uint32_t	count;
	uint32_t	skipped;
	t_err		err;

	memset(out, 0, sizeof(*out));
	/* 1. list every theme name into a 1 MiB buffer */
	t_text		names;

	names_buf = malloc(BROWSE_NAMES_CAP);
	if (names_buf == NULL)
		return (ERR_NO_SPACE);
	names = text_init(names_buf, BROWSE_NAMES_CAP);
	err = library_list(&names, &n);
	if (err != ERR_OK || n == 0)
	{
		free(names_buf);
		return (err);
	}
	/* 2. load and build each theme; broken ones are skipped and counted */
	const char	*name;
	uint32_t	i;

	items = malloc((size_t)n * sizeof(*items));
	details = malloc((size_t)n * sizeof(*details));
	if (items == NULL || details == NULL)
	{
		free(items);
		free(details);
		free(names_buf);
		return (ERR_NO_SPACE);
	}
	count = 0;
	skipped = 0;
	name = names.data;
	for (i = 0; i < n; i++)
	{
		if (entry_add(&items[count], &details[count], name, accent))
			count++;
		else
			skipped++;
		name += strlen(name) + 1;
	}
	if (count == 0)
	{
		free(items);
		free(details);
		free(names_buf);
		out->skipped = skipped;
		return (ERR_OK);
	}
	/* 3. sort items in browse order, then pack each entry with its details */
	t_entry		*entry;

	catalog_sort(items, count);
	entry = entries_place(items, details, count);
	free(items);
	free(details);
	if (entry == NULL)
	{
		free(names_buf);
		return (ERR_NO_SPACE);
	}
	out->names = names_buf;
	out->entry = entry;
	out->count = count;
	out->skipped = skipped;
	return (ERR_OK);
}

void	browse_free(t_browse *b)
{
	free(b->names);
	free(b->entry);
	memset(b, 0, sizeof(*b));
}

uint32_t	browse_find(const t_browse *b, const char *name)
{
	uint32_t	i;

	if (name == NULL)
		return (b->count);
	for (i = 0; i < b->count; i++)
	{
		if (strcmp(b->entry[i].item.name, name) == 0)
			return (i);
	}
	return (b->count);
}

uint32_t	browse_step(const t_browse *b, const char *name, int step)
{
	uint32_t	idx;
	int64_t		rem;

	if (b->count == 0)
		return (0);
	idx = browse_find(b, name);
	if (idx == b->count)
		return (0);
	rem = ((int64_t)idx + (int64_t)step) % (int64_t)b->count;
	if (rem < 0)
		rem += (int64_t)b->count;
	return ((uint32_t)rem);
}

/* B6: as browse_build, hidden themes kept. A stub until task 042 builds
** it (APP-10) */
t_err	browse_build_all(t_accent accent, t_browse *out)
{
	(void)accent;
	memset(out, 0, sizeof(*out));
	return (ERR_NOT_BUILT);
}
