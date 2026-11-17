/* B4: add(add(x)) == add(x) for every case of B3 across all four apps.
** core/includes/CONTRACT.md */
#include "includes_test.h"

int	main(void)
{
	size_t			a;
	size_t			c;
	char			once_buf[4096];
	char			twice_buf[4096];
	char			label[128];
	t_text			once;
	t_text			twice;
	t_include_in	in;

	hw_session_begin();
	for (a = 0; a < sizeof(APPS) / sizeof(APPS[0]); a++)
	{
		for (c = 0; c < sizeof(B3_CASES) / sizeof(B3_CASES[0]); c++)
		{
			snprintf(label, sizeof(label), "%s / %s",
				APPS[a].name, B3_CASES[c].name);
			in = (t_include_in){
				.target = APPS[a].target,
				.text = B3_CASES[c].text,
				.len = B3_CASES[c].text ? strlen(B3_CASES[c].text) : 0,
				.path = APPS[a].path
			};
			once = text_init(once_buf, sizeof(once_buf));
			HW_CHECK(includes_add(&in, &once) == ERR_OK, label);
			in.text = once.data;
			in.len = once.len;
			twice = text_init(twice_buf, sizeof(twice_buf));
			HW_CHECK(includes_add(&in, &twice) == ERR_OK, label);
			check_bytes(label, &twice, once.data, once.len);
		}
	}
	return (hw_done());
}
