/* B4: a callback's error stops the walk and is returned as is.
** core/toml/CONTRACT.md */
#include "../../lib/hwtest.h"
#include "../../../core/toml/toml.h"

typedef struct s_stop
{
	size_t	calls;
	size_t	stop_at;
	t_err	ret;
	t_text	*err;
}	t_stop;

static t_err	on_item(void *ctx, const t_toml_item *it)
{
	t_stop	*s;

	(void)it;
	s = ctx;
	s->calls++;
	if (s->calls < s->stop_at)
		return (ERR_OK);
	snprintf(s->err->data, s->err->cap, "mine\n");
	s->err->len = strlen(s->err->data);
	return (s->ret);
}

static void	expect_stop(const char *name, const char *text, size_t stop_at,
				t_err ret)
{
	char		ebuf[256];
	t_text		err;
	t_stop		s;
	t_toml_cb	cb;
	t_err		r;

	ebuf[0] = '\0';
	err = (t_text){ebuf, sizeof(ebuf), 0, false};
	s = (t_stop){0, stop_at, ret, &err};
	cb = (t_toml_cb){on_item, &s};
	r = toml_read(text, strlen(text), &cb, &err);
	if (r != ret || s.calls != stop_at)
		fprintf(stderr, "%s: returned %d after %zu calls, want %d after %zu\n",
			name, (int)r, s.calls, (int)ret, stop_at);
	HW_CHECK(r == ret, name);
	HW_CHECK(s.calls == stop_at, name);
	if (strcmp(ebuf, "mine\n") != 0)
		fprintf(stderr, "%s: err is \"%s\", want only the callback's\n",
			name, ebuf);
	HW_CHECK(strcmp(ebuf, "mine\n") == 0, name);
}

int	main(void)
{
	hw_session_begin();
	expect_stop("B4 stop at the second of three keys",
		"a = 1\nb = 2\nc = 3\n", 2, ERR_NO_SPACE);
	expect_stop("B4 stop at the first value", "a = 1\nb = 2\n", 1,
		ERR_NOT_FOUND);
	expect_stop("B4 an ERR_BAD_INPUT from the callback comes back as is",
		"a = 1\nb = 2\n", 1, ERR_BAD_INPUT);
	expect_stop("B4 stop before later bad syntax is read",
		"a = 1\nb = @@@\n", 1, ERR_IO);
	expect_stop("B4 stop inside an array", "arr = [1, 2, 3]\nz = 1\n", 2,
		ERR_NO_SPACE);
	expect_stop("B4 stop at an array's opening", "arr = [\n1,\n2,\n]\n", 1,
		ERR_IO);
	expect_stop("B4 stop inside an inline table",
		"t = { a = 1, b = 2, c = 3 }\nz = 1\n", 3, ERR_NOT_FOUND);
	expect_stop("B4 stop under a [[table]]",
		"[[s]]\na = 1\n[[s]]\na = 2\n[[s]]\na = 3\n", 2, ERR_NO_SPACE);
	return (hw_done());
}
