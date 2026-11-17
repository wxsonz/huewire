/* sys/devtools/json/json.h: reads /json/list and a DevTools reply: the
** two JSON texts sys/devtools needs. sys/devtools/json/CONTRACT.md */
#ifndef DEVTOOLS_JSON_H
# define DEVTOOLS_JSON_H

# include "../../../core/types.h"

# define DEVTOOLS_PAGES_CAP 16
# define DEVTOOLS_PATH_CAP 512
# define DEVTOOLS_URL_CAP 2048
# define DEVTOOLS_TYPE_CAP 16
# define DEVTOOLS_KEY_CAP 32
# define DEVTOOLS_JSON_DEPTH_CAP 32

/* one page to talk to: its WebSocket URL's port and path */
typedef struct s_page
{
	uint16_t	port;
	char		path[DEVTOOLS_PATH_CAP];
}	t_page;

/* which pages to take from the list */
typedef struct s_want
{
	uint16_t	port;
	const char	*match;
}	t_want;

/* the pages taken, in the list's order */
typedef struct s_pagelist
{
	uint32_t	count;
	t_page		page[DEVTOOLS_PAGES_CAP];
}	t_pagelist;

/* false when body (len bytes, not NUL-terminated) isn't one JSON array;
** else list holds its pages (up to DEVTOOLS_PAGES_CAP) */
bool	devtools_json_pages(const char *body, size_t len, const t_want *want,
			t_pagelist *list);
/* false when the text isn't one JSON value; else *ours is whether its
** top-level id is 1 and *ok whether result.result.value is "ok" */
bool	devtools_json_reply(const char *text, size_t len, bool *ours,
			bool *ok);

#endif
