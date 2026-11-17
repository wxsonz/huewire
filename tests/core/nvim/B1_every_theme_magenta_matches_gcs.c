/* B1: every theme in $HW_THEMES, accent magenta, tier1 on and off: the palette
** equals gcs's render (gcs_ref.py renders nvim, cached) but for its first
** line and version value. core/nvim/CONTRACT.md */
#include "nvim_test.h"

int	main(void)
{
	return (nt_every_theme(ACCENT_MAGENTA));
}
