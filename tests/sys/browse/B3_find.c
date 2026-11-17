/* B3: browse_find finds exact names by strcmp, and returns count for
** unknown names, NULL, case mismatches, and empty browse.
** sys/browse/CONTRACT.md */
#include "browse_test.h"

int	main(void)
{
	t_browse	b;
	uint32_t	i;

	bt_session();
	/* empty browse */
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK && b.count == 0,
		"empty build");
	HW_CHECK(browse_find(&b, "Alpha") == 0, "empty: name returns count (0)");
	HW_CHECK(browse_find(&b, NULL) == 0, "empty: NULL returns count (0)");
	browse_free(&b);

	/* three named themes */
	bt_write(BT_CONFIG, "Alpha",
		"background = #111111\nforeground = #eeeeee\n");
	bt_write(BT_CONFIG, "beta",
		"background = #0a1428\nforeground = #eeeeee\n");
	bt_write(BT_CONFIG, "Gamma",
		"background = #f4f4f2\nforeground = #222222\n");
	HW_CHECK(browse_build(ACCENT_BLUE, &b) == ERR_OK && b.count == 3,
		"build 3 themes");
	for (i = 0; i < b.count; i++)
		HW_CHECK(browse_find(&b, b.entry[i].item.name) == i,
			"exact name returns its index");
	HW_CHECK(browse_find(&b, "alpha") == b.count,
		"case mismatch Alpha vs alpha returns count");
	HW_CHECK(browse_find(&b, "BETA") == b.count,
		"case mismatch beta vs BETA returns count");
	HW_CHECK(browse_find(&b, "gamma") == b.count,
		"case mismatch Gamma vs gamma returns count");
	HW_CHECK(browse_find(&b, "missing") == b.count,
		"unknown name returns count");
	HW_CHECK(browse_find(&b, "") == b.count,
		"empty string returns count");
	HW_CHECK(browse_find(&b, NULL) == b.count,
		"NULL returns count");
	browse_free(&b);
	return (hw_done());
}
