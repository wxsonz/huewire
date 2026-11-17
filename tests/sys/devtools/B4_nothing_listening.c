/* B4: nothing listening on the port: ERR_OK, ok_pages 0 (Spotify isn't
** running with the port: not an error). sys/devtools/CONTRACT.md */
#include "devtools_test.h"

int	main(void)
{
	unsetenv("HUEWIRE_RECORD");
	ft_run_is("nothing listening", ft_dead_port(), "1", 0);
	return (hw_done());
}
