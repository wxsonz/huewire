/* B10: the flood on each move and the bloom on Enter: Down starts the
** Ripple in the same event-loop turn as preview (recorded line exists
** while ripple.running is true); a move mid-flood restarts from the new
** card; Enter blooms accent (420 ms), then bg (260 ms), then out.
** gui/qml/CONTRACT.md, "The motion" */
#include "qml_test.h"

#include <QQuickItem>
#include <cmath>

static QQuickItem	*find_item(QQuickItem *root, const QString &name)
{
	if (root == nullptr)
		return (nullptr);
	if (root->objectName() == name)
		return (root);
	for (QQuickItem *child : root->childItems())
	{
		QQuickItem	*found = find_item(child, name);

		if (found != nullptr)
			return (found);
	}
	return (nullptr);
}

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

static QColor	accent_of(const QString &name)
{
	if (name == "alpha-start")
		return (QColor("#4c78a8"));
	if (name == "beta-target")
		return (QColor("#59a14f"));
	if (name == "gamma-other")
		return (QColor("#2050a0"));
	return (QColor("#a050a0"));
}

static bool	near_center(QQuickItem *panel, QQuickItem *row,
				QQuickItem *circle)
{
	QPointF	want;
	double	cx;
	double	cy;

	if (panel == nullptr || row == nullptr || circle == nullptr)
		return (false);
	want = row->mapToItem(panel, QPointF(row->width() / 2.0,
		row->height() / 2.0));
	cx = circle->property("centerX").toReal();
	cy = circle->property("centerY").toReal();
	return (std::fabs(cx - want.x()) < 1.0 && std::fabs(cy - want.y()) < 1.0);
}

static void	test_move_flood(const QString &tmp, const QStringList &names)
{
	QString		rec = qt_root(tmp, "b10-move", names[0]) + "/record";
	QtWindow	w;
	QQuickItem	*content = w.window->contentItem();
	QQuickItem	*panel = find_item(content, "panel");
	QQuickItem	*ripple = find_item(content, "ripple");
	QQuickItem	*circle = find_item(ripple, "circle");
	QList<QQuickItem *>	kids;

	BT_CHECK(panel != nullptr && ripple != nullptr && circle != nullptr,
		"panel, ripple and circle exist");
	if (panel == nullptr || ripple == nullptr || circle == nullptr)
		return ;
	kids = panel->childItems();
	BT_CHECK(kids.size() >= 2 && kids.at(0) == ripple,
		"ripple sits above panel colour and under the cards");

	/* 1. Down starts the ripple in the same turn as session.preview */
	QSignalSpy	done_spy(ripple, SIGNAL(done()));
	BT_CHECK(!QFile::exists(rec), "no record before first move");
	w.key(Qt::Key_Down);
	BT_CHECK(ripple->property("running").toBool(),
		"Down starts ripple immediately");
	BT_CHECK(ripple->property("visible").toBool(),
		"ripple is visible immediately on Down");
	BT_CHECK(circle->property("color").value<QColor>() == bg_of(names[1]),
		"flood wears row 1 bg");
	BT_CHECK(near_center(panel, find_item(content, "row-1"), circle),
		"flood starts from row 1 card centre");
	BT_CHECK(bt_until([&] {
		return (!bt_read(rec).isEmpty()
			&& ripple->property("running").toBool());
	}, 2000), "recorded preview line exists while ripple.running is true");
	BT_CHECK(bt_until([&] {
		return (!ripple->property("running").toBool());
	}, 2000), "first flood finishes");
	BT_CHECK(done_spy.count() == 1, "done emitted once");
	BT_CHECK(panel->property("color").value<QColor>() == bg_of(names[1]),
		"panel wears row 1 bg after flood");
	BT_CHECK(!ripple->property("visible").toBool(),
		"ripple hidden after flood");

	/* 2. a move during a flood restarts it from the new card */
	done_spy.clear();
	w.key(Qt::Key_Down);
	QTest::qWait(40);
	BT_CHECK(ripple->property("running").toBool(),
		"still running mid-flood");
	w.key(Qt::Key_Down);
	BT_CHECK(ripple->property("running").toBool(),
		"restarted flood runs immediately");
	BT_CHECK(done_spy.count() == 0, "restart does not emit done");
	BT_CHECK(circle->property("color").value<QColor>() == bg_of(names[3]),
		"restarted flood wears row 3 bg");
	BT_CHECK(near_center(panel, find_item(content, "row-3"), circle),
		"restarted flood starts from row 3 card centre");
	BT_CHECK(bt_until([&] {
		return (!ripple->property("running").toBool());
	}, 2000), "restarted flood finishes");
	BT_CHECK(done_spy.count() == 1, "done emitted once after restart");
	BT_CHECK(panel->property("color").value<QColor>() == bg_of(names[3]),
		"panel wears row 3 bg after restart");
}

static void	test_enter_bloom(const QString &tmp, const QStringList &names)
{
	qt_root(tmp, "b10-bloom", names[0]);
	QtWindow	w;
	QQuickItem	*content = w.window->contentItem();
	QQuickItem	*panel = find_item(content, "panel");
	QQuickItem	*ripple = find_item(content, "ripple");
	QQuickItem	*circle = find_item(ripple, "circle");

	BT_CHECK(panel != nullptr && ripple != nullptr && circle != nullptr,
		"bloom: panel, ripple and circle exist");
	if (panel == nullptr || ripple == nullptr || circle == nullptr)
		return ;

	/* 1. move to row 1, then press Enter */
	QElapsedTimer	t;

	w.key(Qt::Key_Down);
	BT_CHECK(bt_until([&] {
		return (!ripple->property("running").toBool());
	}, 2000), "move flood settles before Enter");

	t.start();
	w.key(Qt::Key_Return);
	BT_CHECK(ripple->property("running").toBool(),
		"Enter starts the bloom immediately");
	BT_CHECK(circle->property("color").value<QColor>() == accent_of(names[1]),
		"bloom starts with row 1 accent");
	BT_CHECK(w.quit.count() == 0, "does not quit during accent bloom");

	/* 2. then a 260 ms ripple of the bg (after the 420 ms accent flood) */
	BT_CHECK(bt_until([&] {
		return (ripple->property("running").toBool()
			&& circle->property("color").value<QColor>()
			== bg_of(names[1]));
	}, 2000), "bloom switches to row 1 bg");
	BT_CHECK(t.elapsed() >= 380, "accent bloom runs ~420 ms before bg");
	BT_CHECK(w.quit.count() == 0, "does not quit during bg flood");

	/* 3. then the out runs and the app quits */
	BT_CHECK(w.quit_seen(10000), "quits after bloom and out");
	BT_CHECK(panel->property("color").value<QColor>() == bg_of(names[1]),
		"panel finishes in row 1 bg");
}

int	main(int argc, char **argv)
{
	QGuiApplication	app(argc, argv);
	QTemporaryDir	tmp;
	QStringList		names;

	qInstallMessageHandler(qt_count_warnings);
	qt_themes(tmp.path());
	names = qt_names(tmp.path());
	test_move_flood(tmp.path(), names);
	test_enter_bloom(tmp.path(), names);
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
