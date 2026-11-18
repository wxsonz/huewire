/* B6: the panel wears the current row: after a Down and the 260 ms
** flood its colour is that row's background, and the header names it.
** gui/qml/CONTRACT.md, "The look" & "The motion" */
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

/* move Down, wait for the flood to finish, then check the panel colour */
static void	move_and_check(QtWindow &w, QObject *ripple, const QString &prev,
				const QString &next, const char *msg)
{
	QColor	old_bg = bg_of(prev);
	QColor	want = bg_of(next);

	w.key(Qt::Key_Down);
	if (ripple != nullptr && ripple->property("running").toBool())
		BT_CHECK(panel_color(w) == old_bg,
			"the panel holds the old background during the flood");
	BT_CHECK(bt_until([&] {
		return (ripple != nullptr && !ripple->property("running").toBool());
	}, 2000), "the flood finishes");
	BT_CHECK(panel_color(w) == want, msg);
	BT_CHECK(ripple != nullptr && !ripple->property("visible").toBool(),
		"the ripple clears after the flood");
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
		QObject		*ripple = w.window->findChild<QObject *>("ripple");

		BT_CHECK(ripple != nullptr, "the ripple exists");
		BT_CHECK(bt_until([&] {
			return (panel_color(w) == bg_of(names[0])); }, 2000),
			"the panel opens in the start row's background");
		move_and_check(w, ripple, names[0], names[1],
			"after Down and the flood, the panel is the next row's background");
		BT_CHECK(title != nullptr && title->property("text").toString()
			== names[1], "the header names the current theme");
		move_and_check(w, ripple, names[1], names[2],
			"Down again: that row's background after the flood");
		move_and_check(w, ripple, names[2], names[3],
			"and the last row's after the flood");
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
