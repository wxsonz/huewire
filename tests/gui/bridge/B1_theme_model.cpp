/* B1: ThemeModel over a session opened with $HW_THEMES: rowCount = count;
** row i's name, colours and group are entry i's. Also over three themes
** whose colours are known. gui/bridge/CONTRACT.md */
#include "bridge_test.h"

#include <QColor>
#include <QVariantList>

static QColor	rgb(t_rgb c)
{
	return (QColor(c.r, c.g, c.b));
}

/* every row of the real theme folder is its entry */
static void	check_all_themes(const QString &root)
{
	const char	*themes;
	Session		s;

	themes = getenv("HW_THEMES");
	if (themes == NULL || !QDir(themes).exists())
		bt_skip("no theme folder (HW_THEMES)");
	QDir().mkpath(root + "/share/ghostty");
	QFile::link(themes, root + "/share/ghostty/themes");
	bt_env(root + "/big", root + "/share");
	BT_CHECK(s.open() == ERR_OK, "open over HW_THEMES");
	ThemeModel	m(s.browse());
	BT_CHECK(s.count() > 800, "more than 800 themes");
	BT_CHECK(m.rowCount() == s.count(), "rowCount = count");
	BT_CHECK(m.rowCount(m.index(0)) == 0, "a list has no children");
	for (int i = 0; i < m.rowCount(); i++)
	{
		const t_entry	*e = &s.browse()->entry[i];
		QModelIndex		ix = m.index(i);
		QVariantList	ansi = m.data(ix, ThemeModel::AnsiRole).toList();
		QString			group = QString(e->item.is_dark ? "dark " : "light ")
			+ catalog_tint_name(e->item.tint);
		bool			ok = (m.data(ix, ThemeModel::NameRole).toString()
				== QString::fromUtf8(e->item.name)
			&& m.data(ix, ThemeModel::BackgroundRole).value<QColor>()
				== rgb(e->item.bg)
			&& m.data(ix, ThemeModel::ForegroundRole).value<QColor>()
				== rgb(e->fg)
			&& m.data(ix, ThemeModel::DarkRole).toBool() == e->item.is_dark
			&& m.data(ix, ThemeModel::GroupRole).toString() == group
			&& ansi.size() == ANSI_COUNT);
		for (int k = 0; ok && k < ANSI_COUNT; k++)
			ok = (ansi[k].value<QColor>() == rgb(e->ansi[k]));
		if (!ok)
		{
			fprintf(stderr, "row %d is not entry %d\n", i, i);
			BT_CHECK(0, "a row is its entry");
			break ;
		}
	}
}

/* three themes with known colours, row by row */
static void	check_known_themes(const QString &root)
{
	Session	s;

	bt_theme(root + "/known", "dark-one", "#101418", "#d8dee9", "#4c78a8");
	bt_theme(root + "/known", "light-one", "#f4f4f0", "#202020", "#2050a0");
	bt_theme(root + "/known", "dark-two", "#281c1c", "#e8d8d8", "#c04040");
	bt_env(root + "/small", root + "/known");
	BT_CHECK(s.open() == ERR_OK, "open over three themes");
	ThemeModel	m(s.browse());
	BT_CHECK(m.rowCount() == 3 && s.count() == 3, "three rows");
	for (int i = 0; i < 3; i++)
	{
		QModelIndex	ix = m.index(i);
		QString		name = m.data(ix, ThemeModel::NameRole).toString();
		QColor		bg = m.data(ix, ThemeModel::BackgroundRole).value<QColor>();
		QString		group = m.data(ix, ThemeModel::GroupRole).toString();
		QVariantList	ansi = m.data(ix, ThemeModel::AnsiRole).toList();

		BT_CHECK(ansi.size() == 16, "sixteen ansi colours");
		if (name == "light-one")
		{
			BT_CHECK(bg == QColor("#f4f4f0"), "light-one's background");
			BT_CHECK(m.data(ix, ThemeModel::ForegroundRole).value<QColor>()
				== QColor("#202020"), "light-one's foreground");
			BT_CHECK(ansi.size() == 16 && ansi[4].value<QColor>()
				== QColor("#2050a0"), "light-one's ansi 4");
			BT_CHECK(!m.data(ix, ThemeModel::DarkRole).toBool(), "light");
			BT_CHECK(group.startsWith("light "), "light-one's group");
		}
		else if (name == "dark-one")
		{
			BT_CHECK(bg == QColor("#101418"), "dark-one's background");
			BT_CHECK(ansi.size() == 16 && ansi[4].value<QColor>()
				== QColor("#4c78a8"), "dark-one's ansi 4");
			BT_CHECK(m.data(ix, ThemeModel::DarkRole).toBool(), "dark");
			BT_CHECK(group.startsWith("dark "), "dark-one's group");
		}
		else
			BT_CHECK(name == "dark-two", "the third theme is dark-two");
	}
	BT_CHECK(!m.data(m.index(3), ThemeModel::NameRole).isValid(),
		"no row 3");
	BT_CHECK(m.roleNames().values().contains("ansi")
		&& m.roleNames().values().contains("group"), "QML role names");
}

int	main(int argc, char **argv)
{
	QCoreApplication	app(argc, argv);
	QTemporaryDir		root;

	check_all_themes(root.path());
	check_known_themes(root.path());
	return (bt_done());
}
