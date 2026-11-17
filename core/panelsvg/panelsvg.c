/* core/panelsvg/panelsvg.c: removes the shadow-* elements of a panel SVG
** and packs it again, byte for byte as gcs. core/panelsvg/CONTRACT.md */
#include "panelsvg.h"

/* not built yet: the task that builds core/panelsvg replaces this */
t_err	panelsvg_strip(const char *svgz, size_t len, t_text *work,
			t_text *out)
{
	(void)svgz;
	(void)len;
	(void)work;
	(void)out;
	return (ERR_NOT_BUILT);
}
