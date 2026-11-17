/* B8: a skin file that is already there is read into prev[i]: its own
** text (name, branding, a comment) is in the written file, every line in
** its order, with colors, dark_colors and light_colors once each (gcs's
** _render_one appends the blocks to a skin that has none, so where the
** branding lands is not checked), and the file is hermes_render's bytes
** with that prev. The other skin (no file) is hermes_render's with prev
** NULL. */
#include "hermes_test.h"

#define OLD "name: my-own-skin\nbranding:\n  agent_name: \"Keep Me\"\n" \
	"# a comment of mine\n"

/* times a line starting "<name>:\n" is in text */
static int	block_count(const char *text, const char *name)
{
	size_t		n;
	const char	*p;
	int			count;

	n = strlen(name);
	count = 0;
	p = text;
	while (p != NULL && *p != '\0')
	{
		if (strncmp(p, name, n) == 0 && p[n] == ':' && p[n + 1] == '\n')
			count++;
		p = strchr(p, '\n');
		if (p != NULL)
			p++;
	}
	return (count);
}

/* 1 when every line of old is a whole line of got, in old's order */
static int	lines_in_order(const char *got, const char *old)
{
	char		line[256];
	const char	*from;
	const char	*end;
	const char	*hit;
	size_t		n;

	from = got;
	while (*old != '\0')
	{
		end = strchr(old, '\n');
		n = end == NULL ? strlen(old) : (size_t)(end - old);
		if (n + 2 > sizeof(line))
			return (0);
		memcpy(line, old, n);
		line[n] = '\n';
		line[n + 1] = '\0';
		hit = from;
		while ((hit = strstr(hit, line)) != NULL && hit != got && hit[-1] != '\n')
			hit++;
		if (hit == NULL)
		{
			fprintf(stderr, "missing or out of order: %.*s\n", (int)n, old);
			return (0);
		}
		from = hit + n + 1;
		old += end == NULL ? n : n + 1;
	}
	return (1);
}

int	main(void)
{
	static const char *const	names[2] = {"alpha", "beta"};
	t_config					c;
	t_schemes					s;
	t_tlog						t;
	t_render					r;
	char						*rbuf;
	char						*got;
	size_t						len;
	const char					*prev[2] = {OLD, NULL};
	char						path[PATH_MAX_LEN];

	hw_session_begin();
	ah_config(&c, 2, names, "");
	ah_put_skin(0, "alpha", OLD, strlen(OLD));
	s = at_single(4);
	at_log_init(&t);
	HW_CHECK(apply_run(at_hermes(), &s, &t.log) == ERR_OK,
		"apply_run is not ERR_OK");
	HW_CHECK(t.log.err.len == 0, "err is not empty");
	ah_skin_path(path, sizeof(path), 0, "alpha");
	got = at_read(path, &len);
	HW_CHECK(got != NULL, "the skin was not written");
	if (got != NULL)
	{
		HW_CHECK(lines_in_order(got, OLD),
			"the skin's own lines are not all there, in their order");
		HW_CHECK(block_count(got, "colors") == 1, "colors: is not there once");
		HW_CHECK(block_count(got, "dark_colors") == 1,
			"dark_colors: is not there once");
		HW_CHECK(block_count(got, "light_colors") == 1,
			"light_colors: is not there once");
	}
	free(got);
	rbuf = ah_render(&s, &c, prev, NULL, &r);
	if (rbuf == NULL)
		return (hw_done());
	HW_CHECK(r.nfiles == 2, "the test's hermes_render did not give 2 files");
	HW_CHECK(at_on_disk(&r), "the skins are not hermes_render's with prev");
	free(rbuf);
	return (hw_done());
}
