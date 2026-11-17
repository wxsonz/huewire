/* B5: CRLF text, no final newline and no file work as the other
** behaviours say. core/settings/CONTRACT.md */
#include "settings_test.h"

static void	b5_crlf(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("[flavor]\r\nuse = 1\r\n", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\r\ndark = \"d\"\r\nuse = 1\r\n",
			"new"), "B5 toml: a new key gets \\r\\n");
	in = st_in("a = 1\r\n", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\r\ndark = \"d\"\r\n\r\na = 1\r\n",
			"top"), "B5 toml: a new section gets \\r\\n");
	in = st_in("[flavor]\r\ndark = \"o\"  # c\r\n", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\r\ndark = \"d\"  # c\r\n", "set"),
		"B5 toml: a set keeps the \\r");
	in = st_in("[flavor]\r\ndark = \"o\"\r\n", "flavor", "dark", NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "", "out"), "B5 toml: take out");
	in = st_in("[flavor]\r\ndark = \"o\"\r\n", "flavor", "dark", NULL);
	st_toml_value(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "o", "val"), "B5 toml: value without the \\r");
	in = st_in("{\r\n\"a\": 1,\r\n\"theme\": \"x\"\r\n}\r\n", NULL, "theme",
			"y");
	st_json(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "{\r\n\"a\": 1,\r\n\"theme\": \"y\"\r\n}\r\n",
			"json"), "B5 json");
	in = st_in("Exec=spotify %U\r\nName=s\r\n", NULL, "spotify", "-f");
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "Exec=spotify -f %U\r\nName=s\r\n", "exec"),
		"B5 exec: the \\r stays");
}

static void	b5_no_final_newline(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in("[flavor]", "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\ndark = \"d\"", "hdr"),
		"B5 toml: a header on the last line");
	in = st_in("[flavor]\nuse = 1", "flavor", "use", "2");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\nuse = \"2\"", "last"),
		"B5 toml: a last line without a newline");
	in = st_in("[flavor]\nuse = 1\nlight = \"l\"", "flavor", "light", NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\nuse = 1", "cut"),
		"B5 toml: take out a last line without a newline");
	in = st_in("{\"theme\":\"x\"}", NULL, "theme", "y");
	st_json(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "{\"theme\":\"y\"}", "json"), "B5 json");
	in = st_in("Exec=spotify", NULL, "spotify", "-f");
	st_exec(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "Exec=spotify -f", "exec"), "B5 exec");
	in = st_in("a|b", NULL, NULL, "c");
	st_flags(&r, &in, true);
	HW_CHECK(st_is(&r, ERR_OK, "a|b|c", "flags"), "B5 flags");
}

static void	b5_no_file(void)
{
	t_st			r;
	t_setting_in	in;

	in = st_in(NULL, "flavor", "dark", "d");
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "[flavor]\ndark = \"d\"\n", "set"),
		"B5 toml set: the section alone");
	in = st_in(NULL, "flavor", "dark", NULL);
	st_toml_set(&r, &in);
	HW_CHECK(st_is(&r, ERR_OK, "", "null"), "B5 toml take out: nothing");
	st_toml_value(&r, &in);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B5 toml value: NOT_FOUND");
	in = st_in(NULL, NULL, "theme", "y");
	st_json(&r, &in);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B5 json: NOT_FOUND");
	in = st_in(NULL, NULL, "spotify", "-f");
	st_exec(&r, &in, true);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B5 exec: NOT_FOUND");
	in = st_in(NULL, NULL, NULL, "-f");
	st_flags(&r, &in, true);
	HW_CHECK(r.err == ERR_NOT_FOUND, "B5 flags: NOT_FOUND");
}

int	main(void)
{
	b5_crlf();
	b5_no_final_newline();
	b5_no_file();
	return (hw_done());
}
