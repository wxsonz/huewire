/* cli/marks/marks.c: `fav`, `unfav`, `hide`, `unhide` and `marks`. Stubs
** until task 044 builds them (APP-10). cli/marks/CONTRACT.md */
#include "../cli.h"
#include "../../sys/marks/marks.h"
#include <stdio.h>

/* every command here, until it is built */
static t_code	not_built(void)
{
	fputs("huewire: not built\n", stderr);
	return (CODE_INTERNAL);
}

t_code	cli_fav(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (not_built());
}

t_code	cli_unfav(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (not_built());
}

t_code	cli_hide(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (not_built());
}

t_code	cli_unhide(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (not_built());
}

t_code	cli_marks(int argc, char *const *argv)
{
	(void)argc;
	(void)argv;
	return (not_built());
}
