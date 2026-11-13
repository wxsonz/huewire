/* cli/main.c: stub (DESK-10): --version works, every command is not built
** yet. cli/CONTRACT.md */
#include <stdio.h>
#include <string.h>

int	main(int argc, char **argv)
{
	if (argc == 2 && strcmp(argv[1], "--version") == 0)
	{
		printf("huewire 0.1.0\n");
		return (0);
	}
	fprintf(stderr, "huewire: not built yet\n");
	return (5);
}
