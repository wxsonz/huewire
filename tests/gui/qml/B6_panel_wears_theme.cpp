/* B6: the panel wears the current row: after a Down (past the ~150 ms
** fade) its colour is that row's background, and the header names it.
** gui/qml/CONTRACT.md, "The look" */
#include "qml_test.h"

static QColor	panel_color(QtWindow &w)
{
	QObject	*panel = w.window->findChild<QObject *>("panel");

	BT_CHECK(panel != nullptr, "the panel exists");
	if (panel == nullptr)
		return (QColor());
	return (panel->property("color").value<QColor>());
}

/* the background qt_themes gave a theme */
static QColor	bg_of(const QString &name)
{
	if (name == "alpha-start")
		return (QColor("#101418"));
	if (name == "beta-target")
		return (QColor("#1c1814"));
	if (name == "gamma-other")
		return (QColor("#f4f4f0"));
	return (QColor("#201020"));
}

/* the panel settles on row i's background (past the fade) */
static bool	settles(QtWindow &w, const QString &name)
{
	QColor	want = bg_of(name);

	return (bt_until([&] { return (panel_color(w) == want); }, 2000));
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	qt_root(tmp.path(), "b6", names[0]);
	{
		QtWindow	w;
		QObject		*title = w.window->findChild<QObject *>("title");

		BT_CHECK(settles(w, names[0]),
			"the panel opens in the start row's background");
		w.key(Qt::Key_Down);
		BT_CHECK(settles(w, names[1]),
			"after Down, the panel is the next row's background");
		BT_CHECK(title != nullptr && title->property("text").toString()
			== names[1], "the header names the current theme");
		w.key(Qt::Key_Down);
		BT_CHECK(settles(w, names[2]), "Down again: that row's background");
		w.key(Qt::Key_Down);
		BT_CHECK(settles(w, names[3]), "and the last row's");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
