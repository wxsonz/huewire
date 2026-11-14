/* core/nvimdata/nvimdata.h: gcs's measured nvim mapping, official ports and
** huewire's loader, as C tables (P-001). core/nvimdata/CONTRACT.md */
#ifndef NVIMDATA_H
# define NVIMDATA_H

# include "../types.h"

/* where a highlight colour comes from (gcs nvim.resolve) */
typedef enum e_nv_kind
{
	NV_NONE,
	NV_ROLE,
	NV_MIX,
	NV_TINT,
	NV_KIND_COUNT
}	t_nv_kind;

/* NV_ROLE: the scheme's role; NV_MIX: mix(bg, fg, t);
** NV_TINT: mix(bg, role, t). t is the JSON's number, read as Python
** float() reads it. */
typedef struct s_nv_colour
{
	t_nv_kind	kind;
	t_role		role;
	double		t;
}	t_nv_colour;

# define NV_BOLD 1u
# define NV_ITALIC 2u
# define NV_UNDERLINE 4u
# define NV_UNDERCURL 8u
# define NV_REVERSE 16u

/* one highlight group, in load_mapping()'s order */
typedef struct s_nv_group
{
	const char	*name;
	t_nv_colour	fg;
	t_nv_colour	bg;
	t_nv_colour	sp;
	uint32_t	styles;
}	t_nv_group;

/* one official port (tier1.json) */
typedef struct s_nv_port
{
	const char	*theme;
	const char	*nvim;
	const char	*activate;
	t_rgb		bg;
	t_rgb		fg;
	t_rgb		terminal[ANSI_COUNT];
}	t_nv_port;

const t_nv_group	*nvimdata_groups(uint32_t *count);
const t_nv_port		*nvimdata_ports(uint32_t *count);
const char			*nvimdata_loader(void);
const char			*nvimdata_digest(void);

#endif
