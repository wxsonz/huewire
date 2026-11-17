/* B4: browse_step on 0, 1, 2 and 3 entries: +1 from last wraps to first,
** -1 from first wraps to last, +1 then -1 returns to start, arbitrary steps
** wrap modulo count, NULL/unlisted/empty return 0. sys/browse/CONTRACT.md */
#include "browse_test.h"
#include <limits.h>

static void	check_one(void)
{
	t_browse	b;
	const char	*n0;

	bt_session();
	bt_write(BT_CONFIG, "only",
		"background = #111111\nforeground = #eeeeee\n");
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK && b.count == 1,
		"1 entry build");
	n0 = b.entry[0].item.name;
	HW_CHECK(browse_step(&b, n0, 1) == 0, "1: +1 -> 0");
	HW_CHECK(browse_step(&b, n0, -1) == 0, "1: -1 -> 0");
	HW_CHECK(browse_step(&b, n0, 0) == 0, "1: 0 -> 0");
	HW_CHECK(browse_step(&b, n0, 7) == 0, "1: +7 -> 0");
	HW_CHECK(browse_step(&b, n0, -7) == 0, "1: -7 -> 0");
	HW_CHECK(browse_step(&b, NULL, 1) == 0, "1: NULL -> 0");
	HW_CHECK(browse_step(&b, "other", -1) == 0, "1: unlisted -> 0");
	browse_free(&b);
}

static void	check_two(void)
{
	t_browse	b;
	const char	*n0;
	const char	*n1;
	uint32_t	nxt;

	bt_session();
	bt_write(BT_CONFIG, "first",
		"background = #111111\nforeground = #eeeeee\n");
	bt_write(BT_CONFIG, "second",
		"background = #f4f4f2\nforeground = #222222\n");
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK && b.count == 2,
		"2 entries build");
	n0 = b.entry[0].item.name;
	n1 = b.entry[1].item.name;
	HW_CHECK(browse_step(&b, n1, 1) == 0, "2: +1 from last -> 0");
	HW_CHECK(browse_step(&b, n0, -1) == 1, "2: -1 from first -> last");
	nxt = browse_step(&b, n0, 1);
	HW_CHECK(browse_step(&b, b.entry[nxt].item.name, -1) == 0,
		"2: +1 then -1 from 0");
	nxt = browse_step(&b, n1, 1);
	HW_CHECK(browse_step(&b, b.entry[nxt].item.name, -1) == 1,
		"2: +1 then -1 from 1");
	HW_CHECK(browse_step(&b, n0, 2) == 0, "2: +2 -> 0");
	HW_CHECK(browse_step(&b, n0, -2) == 0, "2: -2 -> 0");
	HW_CHECK(browse_step(&b, n0, 3) == 1, "2: +3 -> 1");
	HW_CHECK(browse_step(&b, n0, -3) == 1, "2: -3 -> 1");
	HW_CHECK(browse_step(&b, NULL, 1) == 0, "2: NULL -> 0");
	HW_CHECK(browse_step(&b, "nope", -1) == 0, "2: unlisted -> 0");
	browse_free(&b);
}

static void	check_three(void)
{
	t_browse	b;
	uint32_t	i;
	uint32_t	nxt;

	bt_session();
	bt_write(BT_CONFIG, "one",
		"background = #111111\nforeground = #eeeeee\n");
	bt_write(BT_CONFIG, "two",
		"background = #0a1428\nforeground = #eeeeee\n");
	bt_write(BT_CONFIG, "three",
		"background = #f4f4f2\nforeground = #222222\n");
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK && b.count == 3,
		"3 entries build");
	HW_CHECK(browse_step(&b, b.entry[2].item.name, 1) == 0,
		"3: +1 from last -> 0");
	HW_CHECK(browse_step(&b, b.entry[0].item.name, -1) == 2,
		"3: -1 from first -> last");
	for (i = 0; i < 3; i++)
	{
		nxt = browse_step(&b, b.entry[i].item.name, 1);
		HW_CHECK(browse_step(&b, b.entry[nxt].item.name, -1) == i,
			"3: +1 then -1 returns to start");
		HW_CHECK(browse_step(&b, b.entry[i].item.name, 0) == i,
			"3: step 0 stays");
		HW_CHECK(browse_step(&b, b.entry[i].item.name, 3) == i,
			"3: +3 wraps to start");
		HW_CHECK(browse_step(&b, b.entry[i].item.name, -3) == i,
			"3: -3 wraps to start");
	}
	HW_CHECK(browse_step(&b, b.entry[1].item.name, 10) == 2,
		"3: 1 + 10 -> 2");
	HW_CHECK(browse_step(&b, b.entry[1].item.name, -10) == 0,
		"3: 1 - 10 -> 0");
	HW_CHECK(browse_step(&b, b.entry[0].item.name, INT_MIN) < 3,
		"3: INT_MIN stays in range");
	HW_CHECK(browse_step(&b, b.entry[0].item.name, INT_MAX) < 3,
		"3: INT_MAX stays in range");
	HW_CHECK(browse_step(&b, NULL, 1) == 0, "3: NULL -> 0");
	HW_CHECK(browse_step(&b, "nope", -1) == 0, "3: unlisted -> 0");
	browse_free(&b);
}

int	main(void)
{
	t_browse	empty;

	bt_session();
	HW_CHECK(browse_build(ACCENT_BLUE, &empty) == ERR_OK && empty.count == 0,
		"0 entries build");
	HW_CHECK(browse_step(&empty, NULL, 1) == 0, "0: NULL -> 0");
	HW_CHECK(browse_step(&empty, "x", -1) == 0, "0: name -> 0");
	browse_free(&empty);

	check_one();
	check_two();
	check_three();
	return (hw_done());
}
