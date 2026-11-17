/* sys/de_kde/de_kde.c: reads Plasma's state and Breeze's panel SVGs, and
** sets solid-colour wallpapers through plasmashell. sys/de_kde/CONTRACT.md */
#include "de_kde.h"
#include "../../core/kde/kde.h"
#include "../../core/panelsvg/panelsvg.h"
#include "../../core/text/text.h"
#include "../exec/exec.h"
#include "../paths/paths.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define DE_KDE_INI_MAX ((size_t)1024 * 1024)
#define DE_KDE_STDOUT_CAP 4096

typedef struct s_ini_want
{
	const char	*group;
	const char	*key;
}	t_ini_want;

static const char *const	INI_FILES[2] = {"kdeglobals", "plasmarc"};
static const t_ini_want		INI_WANTS[2] = {
	{"General", "ColorScheme"},
	{"Theme", "name"},
};

static bool	is_hws(char c)
{
	return (c == ' ' || c == '\t');
}

static bool	is_ws(char c)
{
	return (c == ' ' || c == '\t' || c == '\n'
		|| c == '\r' || c == '\v' || c == '\f');
}

static bool	is_digits(const char *s, size_t len)
{
	size_t	i;

	if (len == 0)
		return (false);
	for (i = 0; i < len; i++)
	{
		if (s[i] < '0' || s[i] > '9')
			return (false);
	}
	return (true);
}

static bool	is_regular(const char *path)
{
	struct stat	st;

	if (stat(path, &st) != 0)
		return (false);
	return (S_ISREG(st.st_mode));
}

/* reads path into buf (room for max + 1 bytes); ERR_NOT_FOUND when
** missing, ERR_BAD_INPUT when over max bytes, ERR_IO on read failure */
static t_err	read_into_buf(const char *path, char *buf, size_t max,
			size_t *len)
{
	FILE	*f;
	size_t	n;

	/* 1. open the file */
	*len = 0;
	f = fopen(path, "rb");
	if (f == NULL && errno == ENOENT)
		return (ERR_NOT_FOUND);
	if (f == NULL)
		return (ERR_IO);
	/* 2. read one byte past max so an over-sized file is caught */
	n = fread(buf, 1, max + 1, f);
	if (ferror(f) != 0)
	{
		fclose(f);
		return (ERR_IO);
	}
	fclose(f);
	if (n > max)
		return (ERR_BAD_INPUT);
	*len = n;
	return (ERR_OK);
}

/* KConfig INI scan: [Group] headers, # comments, key[$...]=value with
** spaces trimmed; the last matching key wins, or "" when absent */
static t_err	ini_find_key(const char *buf, size_t len, t_ini_want want,
			char *out)
{
	size_t	pos;
	size_t	g_len;
	size_t	k_len;
	bool	in_group;

	out[0] = '\0';
	g_len = strlen(want.group);
	k_len = strlen(want.key);
	in_group = false;
	pos = 0;
	while (pos < len)
	{
		size_t	end;
		size_t	next;
		size_t	s;
		size_t	e;
		size_t	eq;
		size_t	ke;
		size_t	vs;
		size_t	br;

		/* 1. slice one line and trim surrounding whitespace and CR */
		end = pos;
		while (end < len && buf[end] != '\n')
			end++;
		next = (end < len) ? end + 1 : end;
		s = pos;
		e = end;
		while (s < e && is_hws(buf[s]))
			s++;
		while (e > s && (is_hws(buf[e - 1]) || buf[e - 1] == '\r'))
			e--;
		pos = next;
		if (s == e || buf[s] == '#')
			continue ;
		/* 2. [Group] header updates whether we are in the wanted group */
		if (buf[s] == '[')
		{
			if (buf[e - 1] == ']')
				in_group = (e - s - 2 == g_len
						&& memcmp(buf + s + 1, want.group, g_len) == 0);
			continue ;
		}
		if (!in_group)
			continue ;
		/* 3. key=value inside the wanted group; strip [$...] suffixes */
		eq = s;
		while (eq < e && buf[eq] != '=')
			eq++;
		if (eq == e)
			continue ;
		ke = eq;
		while (ke > s && is_hws(buf[ke - 1]))
			ke--;
		while (ke > s && buf[ke - 1] == ']')
		{
			br = ke - 1;
			while (br > s && buf[br] != '[')
				br--;
			if (buf[br] != '[' || br + 2 >= ke || buf[br + 1] != '$')
				break ;
			ke = br;
			while (ke > s && is_hws(buf[ke - 1]))
				ke--;
		}
		if (ke - s != k_len || memcmp(buf + s, want.key, k_len) != 0)
			continue ;
		/* 4. trim the value and keep it if it fits in NAME_MAX_LEN */
		vs = eq + 1;
		while (vs < e && is_hws(buf[vs]))
			vs++;
		if (e - vs >= NAME_MAX_LEN
			|| memchr(buf + vs, '\0', e - vs) != NULL)
			return (ERR_BAD_INPUT);
		memcpy(out, buf + vs, e - vs);
		out[e - vs] = '\0';
	}
	return (ERR_OK);
}

t_err	de_kde_read(const char *config_dir, t_kde_in *k)
{
	char		val[2][NAME_MAX_LEN];
	char		*buf;
	t_err		err;
	uint32_t	i;

	/* 1. edge checks and one scratch buffer for both INI files */
	if (config_dir == NULL || config_dir[0] == '\0' || k == NULL)
		return (ERR_BAD_INPUT);
	memset(val, 0, sizeof(val));
	buf = malloc(DE_KDE_INI_MAX + 1);
	if (buf == NULL)
		return (ERR_NO_SPACE);
	/* 2. read each file (missing means ""); commit only if both pass */
	err = ERR_OK;
	for (i = 0; i < 2 && err == ERR_OK; i++)
	{
		char	path[PATH_MAX_LEN];
		t_text	t;
		size_t	len;

		t = text_init(path, sizeof(path));
		text_put(&t, config_dir);
		text_put(&t, "/");
		text_put(&t, INI_FILES[i]);
		if (t.full)
		{
			err = ERR_BAD_INPUT;
			break ;
		}
		err = read_into_buf(path, buf, DE_KDE_INI_MAX, &len);
		if (err == ERR_NOT_FOUND)
		{
			val[i][0] = '\0';
			err = ERR_OK;
		}
		else if (err == ERR_OK)
			err = ini_find_key(buf, len, INI_WANTS[i], val[i]);
	}
	free(buf);
	if (err != ERR_OK)
		return (err);
	/* 3. write scheme and style into k */
	memcpy(k->scheme, val[0], NAME_MAX_LEN);
	memcpy(k->style, val[1], NAME_MAX_LEN);
	return (ERR_OK);
}

/* first entry of data_dirs holding Breeze's panel-background.svgz */
static t_err	find_panel(const char *data_dirs, const char *dir,
			char *path, bool *found)
{
	const char	*seg;
	size_t		seg_len;
	t_text		t;

	*found = false;
	seg = data_dirs;
	while (seg[0] != '\0')
	{
		seg_len = strcspn(seg, ":");
		if (seg_len > 0)
		{
			t = text_init(path, PATH_MAX_LEN);
			text_putn(&t, seg, seg_len);
			if (seg[seg_len - 1] != '/')
				text_put(&t, "/");
			text_put(&t, "plasma/desktoptheme/default/");
			text_put(&t, dir);
			text_put(&t, "/panel-background.svgz");
			if (t.full)
				return (ERR_NO_SPACE);
			if (is_regular(path))
			{
				*found = true;
				return (ERR_OK);
			}
		}
		if (seg[seg_len] == '\0')
			seg = seg + seg_len;
		else
			seg = seg + seg_len + 1;
	}
	return (ERR_OK);
}

t_err	de_kde_panels(t_text *buf, t_kde_in *k)
{
	char		dirs_buf[PATH_MAX_LEN];
	t_text		dirs;
	char		*in_buf;
	char		*work_buf;
	size_t		off[KDE_PANELS];
	size_t		plen[KDE_PANELS];
	bool		has[KDE_PANELS];
	t_err		err;
	uint32_t	i;

	/* 1. edge checks and the XDG data dir search list */
	if (buf == NULL || buf->data == NULL || buf->full)
		return (ERR_NO_SPACE);
	if (k == NULL)
		return (ERR_BAD_INPUT);
	dirs = text_init(dirs_buf, sizeof(dirs_buf));
	err = paths_data_dirs(&dirs);
	if (err != ERR_OK)
		return (err);
	/* 2. strip each found panel SVG into buf; malloc scratch on first hit */
	in_buf = NULL;
	work_buf = NULL;
	for (i = 0; i < KDE_PANELS && err == ERR_OK; i++)
	{
		char	path[PATH_MAX_LEN];
		bool	found;
		size_t	in_len;
		t_text	work;

		has[i] = false;
		off[i] = 0;
		plen[i] = 0;
		err = find_panel(dirs_buf, kde_panel_dir(i), path, &found);
		if (err != ERR_OK || !found)
			continue ;
		if (in_buf == NULL)
		{
			in_buf = malloc(PANELSVG_IN_MAX + 1);
			work_buf = malloc(PANELSVG_WORK_MIN);
			if (in_buf == NULL || work_buf == NULL)
			{
				err = ERR_NO_SPACE;
				break ;
			}
		}
		err = read_into_buf(path, in_buf, PANELSVG_IN_MAX, &in_len);
		if (err == ERR_NOT_FOUND)
			err = ERR_IO;
		if (err != ERR_OK)
			break ;
		if (buf->len >= buf->cap || buf->cap - buf->len < 21)
		{
			err = ERR_NO_SPACE;
			break ;
		}
		off[i] = buf->len;
		work = text_init(work_buf, PANELSVG_WORK_MIN);
		err = panelsvg_strip(in_buf, in_len, &work, buf);
		if (err != ERR_OK)
			break ;
		plen[i] = buf->len - off[i];
		has[i] = true;
	}
	free(work_buf);
	free(in_buf);
	if (err != ERR_OK)
		return (err);
	/* 3. publish pointers into buf; unfound panels stay NULL, 0 */
	for (i = 0; i < KDE_PANELS; i++)
	{
		if (has[i])
		{
			k->panel[i] = buf->data + off[i];
			k->panel_len[i] = plen[i];
		}
		else
		{
			k->panel[i] = NULL;
			k->panel_len[i] = 0;
		}
	}
	return (ERR_OK);
}

t_err	de_kde_wallpaper(const char *js, const char *hex, uint32_t *n)
{
	const char	*qdbus_argv[6];
	char		out_buf[DE_KDE_STDOUT_CAP];
	t_text		out;
	int			status;
	t_err		err;

	/* 1. edge checks */
	if (n == NULL)
		return (ERR_BAD_INPUT);
	*n = 0;
	if (js == NULL || hex == NULL)
		return (ERR_BAD_INPUT);
	/* 2. evaluate the script in plasmashell; missing qdbus6 or non-zero
	** exit is not an error (Plasma unreachable: 0 changed) */
	qdbus_argv[0] = "qdbus6";
	qdbus_argv[1] = "org.kde.plasmashell";
	qdbus_argv[2] = "/PlasmaShell";
	qdbus_argv[3] = "org.kde.PlasmaShell.evaluateScript";
	qdbus_argv[4] = js;
	qdbus_argv[5] = NULL;
	out = text_init(out_buf, sizeof(out_buf));
	status = 0;
	err = exec_read(qdbus_argv, &out, &status);
	if (err == ERR_NOT_FOUND)
		return (ERR_OK);
	if (err != ERR_OK)
		return (err);
	if (status != 0)
		return (ERR_OK);
	/* 3. trim stdout, then setWallpaper on each all-digit screen */
	size_t		start;
	size_t		end;
	const char	*busctl_argv[15];

	start = 0;
	end = out.len;
	while (start < end && is_ws(out_buf[start]))
		start++;
	while (end > start && is_ws(out_buf[end - 1]))
		end--;
	busctl_argv[0] = "busctl";
	busctl_argv[1] = "--user";
	busctl_argv[2] = "call";
	busctl_argv[3] = "org.kde.plasmashell";
	busctl_argv[4] = "/PlasmaShell";
	busctl_argv[5] = "org.kde.PlasmaShell";
	busctl_argv[6] = "setWallpaper";
	busctl_argv[7] = "sa{sv}u";
	busctl_argv[8] = "org.kde.color";
	busctl_argv[9] = "1";
	busctl_argv[10] = "Color";
	busctl_argv[11] = "s";
	busctl_argv[12] = hex;
	busctl_argv[13] = NULL;
	busctl_argv[14] = NULL;
	while (start < end)
	{
		size_t	comma;
		size_t	slen;

		comma = start;
		while (comma < end && out_buf[comma] != ',')
			comma++;
		slen = comma - start;
		if (is_digits(out_buf + start, slen))
		{
			out_buf[comma] = '\0';
			busctl_argv[13] = out_buf + start;
			status = 0;
			if (exec_run(busctl_argv, &status) == ERR_OK && status == 0)
				(*n)++;
		}
		start = (comma < end) ? comma + 1 : end;
	}
	return (ERR_OK);
}
