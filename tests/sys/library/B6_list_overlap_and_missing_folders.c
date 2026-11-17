/* B6: library_list gives the names of every B1 folder, a name in two
** folders once, sorted by strcmp; a missing folder is skipped.
** sys/library/CONTRACT.md */
#include "library_test.h"

int	main(void)
{
	lt_session();
	/* no theme folder exists at all */
	lt_lists("every folder missing", "");
	/* one folder, others missing; sorted, not in creation order */
	lt_file(LT_DIRS2, "zeta");
	lt_file(LT_DIRS2, "Mid");
	lt_file(LT_DIRS2, "alpha");
	lt_lists("only the last folder exists", "Mid,alpha,zeta");
	/* the same names in two folders */
	lt_file(LT_CONFIG, "alpha");
	lt_file(LT_CONFIG, "config-only");
	lt_lists("a name in config and dirs2", "Mid,alpha,config-only,zeta");
	/* in all four */
	lt_file(LT_DATA, "alpha");
	lt_file(LT_DATA, "zeta");
	lt_file(LT_DATA, "data-only");
	lt_file(LT_DIRS1, "alpha");
	lt_file(LT_DIRS1, "My Theme (dark)");
	lt_lists("overlaps in all four folders",
		"Mid,My Theme (dark),alpha,config-only,data-only,zeta");
	return (hw_done());
}
