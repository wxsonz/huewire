/* cli/list/list.c: `list [--json]`: every theme in browse order
** (sys/browse), one name per line or one JSON array. cli/CONTRACT.md B11 */
#include "../cli.h"

/* not built yet: the swarm task builds it */
t_code	cli_list(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (cli_fail_text("list: not built yet"));
}
