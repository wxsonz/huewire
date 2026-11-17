/* core/panelsvg/panelsvg.h: a Plasma panel SVG without its shadow-*
** elements, as gcs's kde.strip_shadow. core/panelsvg/CONTRACT.md */
#ifndef PANELSVG_H
# define PANELSVG_H

# include "../types.h"

/* the largest svgz taken, and the largest SVG it may unpack to */
# define PANELSVG_IN_MAX ((size_t)1024 * 1024)
# define PANELSVG_XML_MAX ((size_t)4 * 1024 * 1024)
/* scratch that is always enough for those: the SVG, the tree, zlib */
# define PANELSVG_WORK_MIN ((size_t)16 * 1024 * 1024)

t_err	panelsvg_strip(const char *svgz, size_t len, t_text *work,
			t_text *out);

#endif
