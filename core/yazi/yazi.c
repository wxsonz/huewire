/* core/yazi/yazi.c: yazi's flavors (UI colours, code-preview theme) from
** the schemes. The text is gcs's gcs/targets/yazi.py with huewire's names.
** core/yazi/CONTRACT.md */
#include "yazi.h"
#include "../render/render.h"
#include "../text/text.h"

# define YAZI_FILES 4
# define ATTR_BOLD 1u
# define ATTR_ITALIC 2u
# define ATTR_UNDERLINE 4u
# define ATTR_BG_RESET 8u

/* one style: its fg and bg roles (ROLE_COUNT when not set), its attributes */
typedef struct s_style
{
	t_role		fg;
	t_role		bg;
	uint32_t	attr;
}	t_style;

/* one TextMate scope: its name, its selector, its colour, its font style
** ("" for none) */
typedef struct s_scope
{
	const char	*name;
	const char	*scope;
	t_role		fg;
	const char	*font;
}	t_scope;

static const char	*const FILE_NAMES[2] = {"flavor.toml", "tmtheme.xml"};

static const t_scope	TM_SCOPES[] = {
	{"Comment", "comment", ROLE_MUTED, "italic"},
	{"String", "string", ROLE_GREEN, ""},
	{"Number", "constant.numeric", ROLE_ORANGE, ""},
	{"Constant", "constant, constant.language, support.constant",
		ROLE_ORANGE, ""},
	{"Character escape", "constant.character.escape", ROLE_YELLOW, ""},
	{"Keyword", "keyword, storage, keyword.control", ROLE_MAGENTA, ""},
	{"Operator", "keyword.operator", ROLE_SUBTLE, ""},
	{"Function",
		"entity.name.function, support.function, meta.function-call",
		ROLE_BLUE, ""},
	{"Type",
		"entity.name.type, support.type, storage.type, entity.name.class",
		ROLE_YELLOW, ""},
	{"Preprocessor",
		"meta.preprocessor, keyword.control.import, keyword.other.import",
		ROLE_CYAN, ""},
	{"Tag", "entity.name.tag", ROLE_MAGENTA, ""},
	{"Attribute", "entity.other.attribute-name", ROLE_BLUE, ""},
	{"Variable builtin", "variable.language", ROLE_RED, ""},
	{"Heading", "markup.heading", ROLE_BLUE, "bold"},
	{"Bold", "markup.bold", ROLE_FG, "bold"},
	{"Italic", "markup.italic", ROLE_FG, "italic"},
	{"Link", "markup.underline.link", ROLE_BLUE, "underline"},
	{"Inserted", "markup.inserted", ROLE_GREEN, ""},
	{"Deleted", "markup.deleted", ROLE_RED, ""},
	{"Changed", "markup.changed", ROLE_BLUE, ""},
	{"Invalid", "invalid", ROLE_RED, ""},
};

/* the flavor's name: one theme is huewire; a pair is light, then dark */
static const char	*flavor_name(uint32_t count, uint32_t i)
{
	if (count == 1)
		return ("huewire");
	if (i == 0)
		return ("huewire-light");
	return ("huewire-dark");
}

/* <base>/yazi/flavors/<flavor>.yazi/<file>; ERR_BAD_INPUT if it doesn't fit */
static t_err	flavor_path(char *path, const char *base, const char *flavor,
		const char *file)
{
	t_text	t;

	t = text_init(path, PATH_MAX_LEN);
	text_put(&t, base);
	text_put(&t, "/yazi/flavors/");
	text_put(&t, flavor);
	text_put(&t, ".yazi/");
	text_put(&t, file);
	if (t.full)
		return (ERR_BAD_INPUT);
	return (ERR_OK);
}

/* writes `part` after a ", " unless it is the first part of a style */
static void	put_part(t_text *t, bool *first, const char *part)
{
	if (!*first)
		text_put(t, ", ");
	*first = false;
	text_put(t, part);
}

/* one colour part: name = "#rrggbb" */
static void	put_colour(t_text *t, const char *name, t_rgb c, bool *first)
{
	put_part(t, first, name);
	text_put(t, " = \"");
	text_put_hex(t, c);
	text_put(t, "\"");
}

/* the parts of a style, in gcs's order: fg, bg, then the attributes */
static void	put_parts(t_text *t, const t_scheme *s, t_style st, bool *first)
{
	if (st.fg != ROLE_COUNT)
		put_colour(t, "fg", s->role[st.fg], first);
	if (st.bg != ROLE_COUNT)
		put_colour(t, "bg", s->role[st.bg], first);
	if (st.attr & ATTR_BG_RESET)
		put_part(t, first, "bg = \"reset\"");
	if (st.attr & ATTR_BOLD)
		put_part(t, first, "bold = true");
	if (st.attr & ATTR_ITALIC)
		put_part(t, first, "italic = true");
	if (st.attr & ATTR_UNDERLINE)
		put_part(t, first, "underline = true");
}

/* a section's header: [name] */
static void	put_section(t_text *t, const char *name)
{
	text_put(t, "[");
	text_put(t, name);
	text_put(t, "]\n");
}

/* one line of a section: key = { fg = "#..", bold = true } */
static void	put_item(t_text *t, const t_scheme *s, const char *key,
		t_style st)
{
	bool	first;

	first = true;
	text_put(t, key);
	text_put(t, " = { ");
	put_parts(t, s, st, &first);
	text_put(t, " }\n");
}

/* one rule or icon: "\t{ match, fg = "#.." }," */
static void	put_rule(t_text *t, const t_scheme *s, const char *match,
		t_style st)
{
	bool	first;

	first = true;
	text_put(t, "\t{ ");
	text_put(t, match);
	text_put(t, ", ");
	put_parts(t, s, st, &first);
	text_put(t, " },\n");
}

/* <key>name</key><string>text</string>, as a tmTheme dict has it */
static void	put_key_text(t_text *t, const char *key, const char *text)
{
	text_put(t, "<key>");
	text_put(t, key);
	text_put(t, "</key><string>");
	text_put(t, text);
	text_put(t, "</string>");
}

/* <key>name</key><string>#rrggbb</string> */
static void	put_key_hex(t_text *t, const char *key, t_rgb c)
{
	text_put(t, "<key>");
	text_put(t, key);
	text_put(t, "</key><string>");
	text_put_hex(t, c);
	text_put(t, "</string>");
}

/* one scope entry of the tmTheme */
static void	put_scope(t_text *t, const t_scheme *s, const t_scope *sc)
{
	text_put(t, "<dict>");
	put_key_text(t, "name", sc->name);
	put_key_text(t, "scope", sc->scope);
	text_put(t, "<key>settings</key><dict>");
	put_key_hex(t, "foreground", s->role[sc->fg]);
	if (sc->font[0] != '\0')
		put_key_text(t, "fontStyle", sc->font);
	text_put(t, "</dict></dict>\n");
}

static void	write_mgr(t_text *t, const t_scheme *s)
{
	put_section(t, "mgr");
	put_item(t, s, "cwd", (t_style){ROLE_CYAN, ROLE_COUNT, 0});
	put_item(t, s, "find_keyword",
		(t_style){ROLE_YELLOW, ROLE_COUNT,
		ATTR_BOLD | ATTR_ITALIC | ATTR_UNDERLINE});
	put_item(t, s, "find_position",
		(t_style){ROLE_MAGENTA, ROLE_COUNT,
		ATTR_BG_RESET | ATTR_BOLD | ATTR_ITALIC});
	put_item(t, s, "marker_copied", (t_style){ROLE_GREEN, ROLE_GREEN, 0});
	put_item(t, s, "marker_cut", (t_style){ROLE_RED, ROLE_RED, 0});
	put_item(t, s, "marker_marked", (t_style){ROLE_CYAN, ROLE_CYAN, 0});
	put_item(t, s, "marker_selected",
		(t_style){ROLE_YELLOW, ROLE_YELLOW, 0});
	put_item(t, s, "count_copied", (t_style){ROLE_BG, ROLE_GREEN, 0});
	put_item(t, s, "count_cut", (t_style){ROLE_BG, ROLE_RED, 0});
	put_item(t, s, "count_selected", (t_style){ROLE_BG, ROLE_YELLOW, 0});
	put_item(t, s, "border_style", (t_style){ROLE_OVERLAY, ROLE_COUNT, 0});
	text_put(t, "\n");
}

static void	write_indicator(t_text *t, const t_scheme *s)
{
	put_section(t, "indicator");
	put_item(t, s, "parent", (t_style){ROLE_FG, ROLE_SURFACE2, 0});
	put_item(t, s, "current", (t_style){ROLE_SEL_FG, ROLE_SEL_BG, 0});
	put_item(t, s, "preview",
		(t_style){ROLE_COUNT, ROLE_COUNT, ATTR_UNDERLINE});
	text_put(t, "\n");
}

static void	write_tabs(t_text *t, const t_scheme *s)
{
	put_section(t, "tabs");
	put_item(t, s, "active",
		(t_style){ROLE_ON_ACCENT, ROLE_ACCENT, ATTR_BOLD});
	put_item(t, s, "inactive", (t_style){ROLE_ACCENT, ROLE_SURFACE1, 0});
	text_put(t, "\n");
}

static void	write_mode(t_text *t, const t_scheme *s)
{
	put_section(t, "mode");
	put_item(t, s, "normal_main",
		(t_style){ROLE_ON_ACCENT, ROLE_ACCENT, ATTR_BOLD});
	put_item(t, s, "normal_alt", (t_style){ROLE_ACCENT, ROLE_SURFACE1, 0});
	put_item(t, s, "select_main",
		(t_style){ROLE_BG, ROLE_MAGENTA, ATTR_BOLD});
	put_item(t, s, "select_alt", (t_style){ROLE_MAGENTA, ROLE_SURFACE1, 0});
	put_item(t, s, "unset_main", (t_style){ROLE_BG, ROLE_RED, ATTR_BOLD});
	put_item(t, s, "unset_alt", (t_style){ROLE_RED, ROLE_SURFACE1, 0});
	text_put(t, "\n");
}

static void	write_status(t_text *t, const t_scheme *s)
{
	put_section(t, "status");
	put_item(t, s, "overall", (t_style){ROLE_FG, ROLE_SURFACE0, 0});
	put_item(t, s, "perm_sep", (t_style){ROLE_MUTED, ROLE_COUNT, 0});
	put_item(t, s, "perm_type", (t_style){ROLE_GREEN, ROLE_COUNT, 0});
	put_item(t, s, "perm_read", (t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_item(t, s, "perm_write", (t_style){ROLE_RED, ROLE_COUNT, 0});
	put_item(t, s, "perm_exec", (t_style){ROLE_CYAN, ROLE_COUNT, 0});
	put_item(t, s, "progress_label",
		(t_style){ROLE_FG, ROLE_COUNT, ATTR_BOLD});
	put_item(t, s, "progress_normal",
		(t_style){ROLE_ACCENT, ROLE_SURFACE2, 0});
	put_item(t, s, "progress_error", (t_style){ROLE_RED, ROLE_SURFACE2, 0});
	text_put(t, "\n");
}

static void	write_which(t_text *t, const t_scheme *s)
{
	put_section(t, "which");
	put_item(t, s, "mask", (t_style){ROLE_COUNT, ROLE_SURFACE0, 0});
	put_item(t, s, "cand", (t_style){ROLE_CYAN, ROLE_COUNT, 0});
	put_item(t, s, "rest", (t_style){ROLE_MUTED, ROLE_COUNT, 0});
	put_item(t, s, "desc", (t_style){ROLE_MAGENTA, ROLE_COUNT, 0});
	put_item(t, s, "separator_style", (t_style){ROLE_MUTED, ROLE_COUNT, 0});
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	text_put(t, "\n");
}

/* the popups: each its own section, in gcs's order */
static void	write_popups(t_text *t, const t_scheme *s)
{
	put_section(t, "confirm");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "title", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	text_put(t, "\n");
	put_section(t, "spot");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "title", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "tbl_col", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "tbl_cell", (t_style){ROLE_SEL_FG, ROLE_SEL_BG, 0});
	text_put(t, "\n");
	put_section(t, "pick");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "active", (t_style){ROLE_MAGENTA, ROLE_COUNT, ATTR_BOLD});
	text_put(t, "\n");
	put_section(t, "input");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "selected", (t_style){ROLE_SEL_FG, ROLE_SEL_BG, 0});
	text_put(t, "\n");
	put_section(t, "cmp");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "active", (t_style){ROLE_SEL_FG, ROLE_SEL_BG, 0});
	text_put(t, "\n");
	put_section(t, "tasks");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "hovered", (t_style){ROLE_MAGENTA, ROLE_COUNT, ATTR_BOLD});
	text_put(t, "\n");
	put_section(t, "help");
	put_item(t, s, "border", (t_style){ROLE_ACCENT, ROLE_COUNT, 0});
	put_item(t, s, "chord", (t_style){ROLE_CYAN, ROLE_COUNT, 0});
	put_item(t, s, "hovered",
		(t_style){ROLE_SEL_FG, ROLE_SEL_BG, ATTR_BOLD});
	text_put(t, "\n");
}

static void	write_notify(t_text *t, const t_scheme *s)
{
	put_section(t, "notify");
	put_item(t, s, "title_info", (t_style){ROLE_GREEN, ROLE_COUNT, 0});
	put_item(t, s, "title_warn", (t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_item(t, s, "title_error", (t_style){ROLE_RED, ROLE_COUNT, 0});
	text_put(t, "\n");
}

static void	write_filetype(t_text *t, const t_scheme *s)
{
	text_put(t, "[filetype]\nrules = [\n");
	put_rule(t, s, "mime = \"**/image/*\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "mime = \"**/{audio,video}/*\"",
		(t_style){ROLE_MAGENTA, ROLE_COUNT, 0});
	put_rule(t, s, "mime = \"**/application/"
		"{zip,rar,7z*,tar,gzip,xz,zstd,bzip*,lzma,compress,archive,"
		"cpio,arj,xar,ms-cab*}\"",
		(t_style){ROLE_RED, ROLE_COUNT, 0});
	put_rule(t, s, "mime = \"**/application/{pdf,doc,rtf}\"",
		(t_style){ROLE_CYAN, ROLE_COUNT, 0});
	put_rule(t, s, "mime = \"vfs/{absent,stale}\"",
		(t_style){ROLE_MUTED, ROLE_COUNT, 0});
	put_rule(t, s, "url = \"*\", is = \"orphan\"",
		(t_style){ROLE_COUNT, ROLE_RED_BG, 0});
	put_rule(t, s, "url = \"*\", is = \"exec\"",
		(t_style){ROLE_GREEN, ROLE_COUNT, 0});
	put_rule(t, s, "url = \"*\", is = \"dummy\"",
		(t_style){ROLE_COUNT, ROLE_RED_BG, 0});
	put_rule(t, s, "url = \"*/\", is = \"dummy\"",
		(t_style){ROLE_COUNT, ROLE_RED_BG, 0});
	put_rule(t, s, "url = \"*/\"", (t_style){ROLE_BLUE, ROLE_COUNT, 0});
	text_put(t, "]\n\n");
}

/* the icons' glyphs are Nerd Font characters, written here as UTF-8 */
static void	write_icon(t_text *t, const t_scheme *s)
{
	text_put(t, "[icon]\nconds = [\n");
	put_rule(t, s, "if = \"orphan\", text = \"\xef\x84\xa7\"",
		(t_style){ROLE_RED, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"link\", text = \"\xef\x92\x81\"",
		(t_style){ROLE_MUTED, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"block\", text = \"\xef\x83\x89\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"char\", text = \"\xef\x87\x80\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"fifo\", text = \"\xef\x87\x91\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"sock\", text = \"\xef\x87\xa4\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"sticky\", text = \"\xef\x82\x8d\"",
		(t_style){ROLE_YELLOW, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"dummy\", text = \"\xef\x81\x97\"",
		(t_style){ROLE_RED, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"dir & hovered\", text = \"\xee\x97\xbe\"",
		(t_style){ROLE_BLUE, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"dir\", text = \"\xee\x97\xbf\"",
		(t_style){ROLE_BLUE, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"exec\", text = \"\xef\x92\x89\"",
		(t_style){ROLE_GREEN, ROLE_COUNT, 0});
	put_rule(t, s, "if = \"!dir\", text = \"\xef\x85\x9b\"",
		(t_style){ROLE_FG, ROLE_COUNT, 0});
	text_put(t, "]\n");
}

/* flavor.toml: the UI colours, as gcs writes them */
static void	write_flavor(t_text *t, const t_scheme *s)
{
	/* 1. huewire's first line, then the theme's name */
	text_put(t, "# generated by huewire; do not edit (run `huewire set` "
		"instead)\n");
	text_put(t, "# theme: ");
	text_put(t, s->theme_name);
	text_put(t, "\n\n");
	/* 2. the file manager's own parts */
	write_mgr(t, s);
	write_indicator(t, s);
	write_tabs(t, s);
	write_mode(t, s);
	write_status(t, s);
	write_which(t, s);
	/* 3. the popups and the notifications */
	write_popups(t, s);
	write_notify(t, s);
	/* 4. the file types, then their icons */
	write_filetype(t, s);
	write_icon(t, s);
}

/* tmtheme.xml: the syntax colours for code previews, as gcs writes them */
static void	write_tmtheme(t_text *t, const t_scheme *s)
{
	/* 1. gcs's first lines, with huewire's names */
	text_put(t, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
	text_put(t, "<!-- generated by huewire; do not edit -->\n");
	text_put(t, "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
		"\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n");
	text_put(t, "<plist version=\"1.0\"><dict><key>name</key>"
		"<string>huewire</string><key>settings</key><array>\n");
	/* 2. the editor's own colours */
	text_put(t, "<dict><key>settings</key><dict>");
	put_key_hex(t, "background", s->role[ROLE_BG]);
	put_key_hex(t, "foreground", s->role[ROLE_FG]);
	put_key_hex(t, "caret", s->role[ROLE_CURSOR]);
	put_key_hex(t, "selection", s->role[ROLE_SEL_BG]);
	put_key_hex(t, "lineHighlight", s->role[ROLE_SURFACE0]);
	put_key_hex(t, "gutterForeground", s->role[ROLE_MUTED]);
	text_put(t, "</dict></dict>\n");
	/* 3. one entry per scope */
	size_t	k;

	for (k = 0; k < sizeof(TM_SCOPES) / sizeof(TM_SCOPES[0]); k++)
		put_scope(t, s, &TM_SCOPES[k]);
	text_put(t, "</array></dict></plist>\n");
}

t_err	yazi_render(const t_target_in *in, t_render *out)
{
	char		path[YAZI_FILES][PATH_MAX_LEN];
	uint32_t	count;
	uint32_t	i;
	uint32_t	j;

	/* 1. one theme or a pair, and a config folder: else out is untouched */
	if (in->schemes == NULL || in->dir[BASE_CONFIG] == NULL)
		return (ERR_BAD_INPUT);
	count = in->schemes->count;
	if (count != 1 && count != 2)
		return (ERR_BAD_INPUT);
	/* 2. every path, before out changes: one too long is bad input */
	t_err	err;

	for (i = 0; i < count; i++)
	{
		for (j = 0; j < 2; j++)
		{
			err = flavor_path(path[i * 2 + j], in->dir[BASE_CONFIG],
					flavor_name(count, i), FILE_NAMES[j]);
			if (err != ERR_OK)
				return (err);
		}
	}
	/* 3. each file in order: its path, then its bytes */
	for (i = 0; i < count; i++)
	{
		for (j = 0; j < 2; j++)
		{
			render_file_begin(out, path[i * 2 + j]);
			if (out->err != ERR_OK)
				return (out->err);
			if (j == 0)
				write_flavor(&out->text, &in->schemes->scheme[i]);
			else
				write_tmtheme(&out->text, &in->schemes->scheme[i]);
			render_file_end(out);
		}
	}
	/* 4. text that didn't fit means ERR_NO_SPACE */
	if (out->text.full)
		out->err = ERR_NO_SPACE;
	return (out->err);
}
