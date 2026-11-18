/* B4: seen: 12 names give the last 10, newest first; seen of one already in
** recent moves it to the front; hidden name is unhidden.
** sys/marks/CONTRACT.md */
#include "marks_test.h"

int	main(void)
{
	static t_marks	m;
	char			name[32];
	uint32_t		i;

	hw_session_begin();
	memset(&m, 0, sizeof(m));
	for (i = 0; i < 12; i++)
	{
		snprintf(name, sizeof(name), "t%u", i);
		HW_CHECK(marks_seen(&m, name) == ERR_OK, "seen failed");
	}
	HW_CHECK(m.nrecent == MARKS_RECENT, "nrecent is 10");
	for (i = 0; i < MARKS_RECENT; i++)
	{
		snprintf(name, sizeof(name), "t%u", 11 - i);
		HW_CHECK(strcmp(m.recent[i], name) == 0,
			"recent order after 12 seen");
	}
	HW_CHECK(marks_of(&m, "t0") == MARK_NONE, "t0 fell off");
	HW_CHECK(marks_of(&m, "t1") == MARK_NONE, "t1 fell off");
	HW_CHECK(marks_of(&m, "t2") == MARK_RECENT, "t2 still recent");
	/* move oldest ("t2") to front */
	HW_CHECK(marks_seen(&m, "t2") == ERR_OK, "seen existing failed");
	HW_CHECK(m.nrecent == MARKS_RECENT, "count stayed 10");
	HW_CHECK(strcmp(m.recent[0], "t2") == 0, "t2 moved to front");
	HW_CHECK(strcmp(m.recent[1], "t11") == 0, "t11 is now second");
	HW_CHECK(strcmp(m.recent[9], "t3") == 0, "t3 is now last");
	/* seen of a hidden name unhides it */
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "secret") == ERR_OK,
		"hide secret");
	HW_CHECK(marks_seen(&m, "secret") == ERR_OK, "seen secret");
	HW_CHECK(m.nhidden == 0 && strcmp(m.recent[0], "secret") == 0
		&& marks_of(&m, "secret") == MARK_RECENT,
		"seen unhid secret and put it at front");
	return (hw_done());
}
