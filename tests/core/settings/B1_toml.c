/* B1: toml: set then value gives the value; other keys and comments stay;
** set twice == once; set then take out == the start.
** core/settings/CONTRACT.md */
#include "settings_test.h"

#define YAZI "# yazi\n[mgr]\nratio = [1, 4, 3]\n\n[flavor]\n# mine\n" \
	"use = \"x\"\ndark = \"old\"\nlight = 'l'\n\n[icon]\na = 1\n"

static void	b1_set_then_value(void)
{
	t_st			r;
	t_st			v;
	t_setting_in	in;

	in = st_in(YAZI, "flavor", "dark", "huewire-dark");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "# yazi\n[mgr]\nratio = [1, 4, 3]\n\n[flavor]"
			"\n# mine\nuse = \"x\"\ndark = \"huewire-dark\"\nlight = 'l'\n\n"
			"[icon]\na = 1\n", "replace"),
		"B1 a key is replaced in place, the rest kept");
	in = st_in(r.buf, "flavor", "dark", NULL);
	st_toml_value(&v, &in);
	HW_CHECK(st_is(&v, ERR_OK, "huewire-dark", "value"),
		"B1 value gives what set wrote");
	in = st_in(YAZI, "flavor", "light", NULL);
	st_toml_value(&v, &in);
	HW_CHECK(st_is(&v, ERR_OK, "l", "literal"),
		"B1 value reads a 'literal' string");
	in = st_in(YAZI, "flavor", "ratio", NULL);
	st_toml_value(&v, &in);
	HW_CHECK(v.err == ERR_NOT_FOUND, "B1 a key of another section is none");
	in = st_in(YAZI, "flavor", "nope", NULL);
	st_toml_value(&v, &in);
	HW_CHECK(v.err == ERR_NOT_FOUND, "B1 a missing key is NOT_FOUND");
	in = st_in(YAZI, "nope", "dark", NULL);
	st_toml_value(&v, &in);
	HW_CHECK(v.err == ERR_NOT_FOUND, "B1 a missing section is NOT_FOUND");
}

static void	b1_new_key_and_section(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("[flavor]\nuse = \"x\"\n", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\ndark = \"d\"\nuse = \"x\"\n", "new"),
		"B1 a new key goes right after the header");
	in = st_in("a = 1\n", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\ndark = \"d\"\n\na = 1\n", "top"),
		"B1 no section: it goes on top with an empty line");
	in = st_in("[a]\nb = 1\n[flavor]\n", "flavor", "dark", "d\"q");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[a]\nb = 1\n[flavor]\ndark = \"d\\\"q\"\n",
			"escape"), "B1 a quote in the value is escaped");
}

static void	b1_set_twice_is_once(void)
{
	t_st			once;
	t_st			twice;
	t_setting_in	in;
	const char		*start[] = {YAZI, "a = 1\n", "", "[flavor]\n"};
	size_t			i;

	for (i = 0; i < sizeof(start) / sizeof(*start); i++)
	{
		in = st_in(start[i], "flavor", "dark", "v");
		st_toml_set(&once, &in);
		in = st_in(once.buf, "flavor", "dark", "v");
		st_toml_set(&twice, &in);
		HW_CHECK(once.err == ERR_OK && st_is(&twice, ERR_OK, once.buf,
				"twice"), "B1 set twice == once");
	}
}

static void	b1_round_trips(void)
{
	t_st			set;
	t_st			back;
	t_setting_in	in;
	const char		*had_key = "[flavor]\n# c\ndark=\"old\"\nuse = 1\n";
	const char		*no_key[] = {"[flavor]\n# c\nuse = 1\n", "a = 1\n",
		"[x]\na = 1\n", "", "[flavor]\nuse = 1", "a = 1"};
	size_t			i;

	in = st_in(had_key, "flavor", "dark", "new");
	st_toml_set(&set, &in);
	in = st_in(set.buf, "flavor", "dark", "old");
	st_toml_set(&back, &in);
	HW_CHECK(st_is(&back, ERR_OK, had_key, "old"),
		"B1 set(set(x, v), old) == x, whatever the spacing was");
	for (i = 0; i < sizeof(no_key) / sizeof(*no_key); i++)
	{
		in = st_in(no_key[i], "flavor", "dark", "new");
		st_toml_set(&set, &in);
		in = st_in(set.buf, "flavor", "dark", NULL);
		st_toml_set(&back, &in);
		HW_CHECK(st_is(&back, ERR_OK, no_key[i], "null"),
			"B1 set(set(x, v), NULL) == x when the key wasn't there");
	}
}

static void	b1_take_out(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("[flavor]\ndark = \"d\"\n\n[x]\na = 1\n", "flavor", "dark",
			NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[x]\na = 1\n", "gone"),
		"B1 a section left with empty lines goes too");
	in = st_in("[flavor]\n# c\ndark = \"d\"\n", "flavor", "dark", NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\n# c\n", "kept"),
		"B1 a section with a comment stays");
	in = st_in("[flavor]\nuse = 1\n", "flavor", "dark", NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\nuse = 1\n", "absent"),
		"B1 taking out a missing key changes nothing");
}

static void	b1_full_out(void)
{
	char			buf[8];
	t_text			out;
	t_setting_in	in;

	out = text_init(buf, sizeof(buf));
	in = st_in("[flavor]\n", "flavor", "dark", "value");
	HW_CHECK(settings_toml_set(&in, &out) == ERR_NO_SPACE,
		"B1 a full out is NO_SPACE");
}

int	main(void)
{
	b1_set_then_value();
	b1_new_key_and_section();
	b1_set_twice_is_once();
	b1_round_trips();
	b1_take_out();
	b1_full_out();
	return (hw_done());
}
