/* B3: apply: each op and its undo; FAV unhides; HIDE takes out of fav and
** recent; twice = once; full list gives ERR_NO_SPACE without modifying m.
** sys/marks/CONTRACT.md */
#include "marks_test.h"

static void	test_ops_and_undo(void)
{
	static t_marks	m;

	memset(&m, 0, sizeof(m));
	HW_CHECK(marks_of(&m, "A") == MARK_NONE, "empty -> NONE");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "A") == ERR_OK, "fav A");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "B") == ERR_OK, "fav B");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "A") == ERR_OK, "fav A twice");
	HW_CHECK(m.nfav == 2 && strcmp(m.fav[0], "A") == 0
		&& strcmp(m.fav[1], "B") == 0, "fav order/dedup");
	HW_CHECK(marks_of(&m, "A") == MARK_FAV, "A is FAV");
	HW_CHECK(marks_apply(&m, MARK_OP_UNFAV, "A") == ERR_OK, "unfav A");
	HW_CHECK(marks_apply(&m, MARK_OP_UNFAV, "A") == ERR_OK,
		"unfav A twice");
	HW_CHECK(m.nfav == 1 && strcmp(m.fav[0], "B") == 0, "unfav kept B");
	HW_CHECK(marks_of(&m, "A") == MARK_NONE, "A unfav -> NONE");
	HW_CHECK(marks_seen(&m, "B") == ERR_OK, "seen B");
	HW_CHECK(marks_of(&m, "B") == MARK_FAV, "FAV beats RECENT");
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "B") == ERR_OK, "hide B");
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "B") == ERR_OK, "hide B twice");
	HW_CHECK(m.nfav == 0 && m.nrecent == 0 && m.nhidden == 1
		&& strcmp(m.hidden[0], "B") == 0, "hide removed fav and recent");
	HW_CHECK(marks_of(&m, "B") == MARK_HIDDEN, "B is HIDDEN");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "B") == ERR_OK,
		"fav hidden B unhides it");
	HW_CHECK(m.nhidden == 0 && m.nfav == 1
		&& strcmp(m.fav[0], "B") == 0, "fav of hidden");
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "C") == ERR_OK, "hide C");
	HW_CHECK(marks_apply(&m, MARK_OP_UNHIDE, "C") == ERR_OK, "unhide C");
	HW_CHECK(marks_apply(&m, MARK_OP_UNHIDE, "C") == ERR_OK,
		"unhide C twice");
	HW_CHECK(m.nhidden == 0 && marks_of(&m, "C") == MARK_NONE,
		"unhide C -> NONE");
}

static void	test_full_lists(void)
{
	static t_marks	m;
	uint32_t		i;

	memset(&m, 0, sizeof(m));
	for (i = 0; i < MARKS_MAX; i++)
		snprintf(m.fav[i], NAME_MAX_LEN, "f-%u", i);
	m.nfav = MARKS_MAX;
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "hid") == ERR_OK, "hide one");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "hid") == ERR_NO_SPACE,
		"full fav gives ERR_NO_SPACE");
	HW_CHECK(m.nfav == MARKS_MAX && m.nhidden == 1
		&& strcmp(m.hidden[0], "hid") == 0,
		"ERR_NO_SPACE on fav left m unchanged");
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "f-0") == ERR_OK,
		"fav already present succeeds even when full");

	memset(&m, 0, sizeof(m));
	for (i = 0; i < MARKS_MAX; i++)
		snprintf(m.hidden[i], NAME_MAX_LEN, "h-%u", i);
	m.nhidden = MARKS_MAX;
	HW_CHECK(marks_apply(&m, MARK_OP_FAV, "keep") == ERR_OK, "fav one");
	HW_CHECK(marks_seen(&m, "keep") == ERR_OK, "seen one");
	HW_CHECK(marks_apply(&m, MARK_OP_HIDE, "keep") == ERR_NO_SPACE,
		"full hidden gives ERR_NO_SPACE");
	HW_CHECK(m.nhidden == MARKS_MAX && m.nfav == 1 && m.nrecent == 1
		&& strcmp(m.fav[0], "keep") == 0,
		"ERR_NO_SPACE on hidden left m unchanged");
}

int	main(void)
{
	hw_session_begin();
	test_ops_and_undo();
	test_full_lists();
	return (hw_done());
}
