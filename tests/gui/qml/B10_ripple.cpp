/* B10: Ripple.qml grows a circle from (cx, cy) over ms (OutQuad) to
** cover the farthest corner, emits done once, restarts on a new start,
** and clear() hides it. gui/qml/CONTRACT.md */
#include "qml_test.h"

#include <QQuickItem>
#include <cmath>

static const char	QML_HOST[] =
	"import QtQuick\n"
	"Window {\n"
	"    width: 400\n"
	"    height: 300\n"
	"    visible: true\n"
	"    Item {\n"
	"        objectName: \"host\"\n"
	"        width: 400\n"
	"        height: 300\n"
	"        Ripple {\n"
	"            id: ripple\n"
	"        }\n"
	"    }\n"
	"}\n";

static QQuickItem	*find_circle(QQuickItem *ripple)
{
	if (ripple == nullptr)
		return (nullptr);
	for (QQuickItem *child : ripple->childItems())
		return (child);
	return (nullptr);
}

static void	ripple_start(QQuickItem *ripple, double cx, double cy,
				const QColor &colour, int ms)
{
	bool	ok;

	ok = QMetaObject::invokeMethod(ripple, "start",
		Q_ARG(QVariant, cx), Q_ARG(QVariant, cy),
		Q_ARG(QVariant, colour), Q_ARG(QVariant, ms));
	BT_CHECK(ok, "invoke Ripple.start");
}

static void	ripple_clear(QQuickItem *ripple)
{
	bool	ok;

	ok = QMetaObject::invokeMethod(ripple, "clear");
	BT_CHECK(ok, "invoke Ripple.clear");
}

static bool	covers_point(QQuickItem *circle, double cx, double cy,
				double px, double py)
{
	double	r;
	double	mid_x;
	double	mid_y;
	double	dist;

	if (circle == nullptr)
		return (false);
	r = circle->property("radius").toReal();
	mid_x = circle->x() + circle->width() / 2.0;
	mid_y = circle->y() + circle->height() / 2.0;
	dist = std::hypot(px - mid_x, py - mid_y);
	return (std::fabs(mid_x - cx) < 0.5 && std::fabs(mid_y - cy) < 0.5
		&& r >= dist - 1e-6);
}

static void	test_flood_and_clear(QQuickItem *ripple, QQuickItem *circle)
{
	QSignalSpy	done_spy(ripple, SIGNAL(done()));
	QColor		c("#4c78a8");

	BT_CHECK(done_spy.isValid(), "done signal spy is valid");
	BT_CHECK(!ripple->property("visible").toBool(), "hidden before start");
	BT_CHECK(!ripple->property("running").toBool(), "not running before start");

	/* 1. start from (0, 0) with ms 100 */
	ripple_start(ripple, 0.0, 0.0, c, 100);
	BT_CHECK(ripple->property("visible").toBool(), "visible after start");
	BT_CHECK(ripple->property("running").toBool(), "running after start");
	BT_CHECK(done_spy.count() == 0, "done not emitted immediately");

	/* 2. after ~150 ms: covers (400, 300), radius >= 500, done once */
	QTest::qWait(150);
	BT_CHECK(bt_until([&] {
		return (!ripple->property("running").toBool());
	}, 1000), "running false after flood");
	BT_CHECK(done_spy.count() == 1, "done emitted once");
	BT_CHECK(circle->property("radius").toReal() >= 500.0,
		"circle radius >= 500");
	BT_CHECK(covers_point(circle, 0.0, 0.0, 400.0, 300.0),
		"circle centred at (0, 0) covers (400, 300)");
	BT_CHECK(circle->property("color").value<QColor>() == c,
		"circle wears the flood colour");

	/* 3. clear() hides it */
	ripple_clear(ripple);
	BT_CHECK(!ripple->property("visible").toBool(), "clear() hides ripple");
	BT_CHECK(!ripple->property("running").toBool(), "clear() not running");
}

static void	test_restart_and_cancel(QQuickItem *ripple, QQuickItem *circle)
{
	QSignalSpy	done_spy(ripple, SIGNAL(done()));
	QColor		c1("#4c78a8");
	QColor		c2("#59a14f");

	/* 1. start, then restart from the opposite corner while running */
	ripple_start(ripple, 0.0, 0.0, c1, 300);
	QTest::qWait(20);
	BT_CHECK(ripple->property("running").toBool(), "running before restart");
	ripple_start(ripple, 400.0, 300.0, c2, 100);
	BT_CHECK(ripple->property("running").toBool(), "running after restart");
	BT_CHECK(done_spy.count() == 0, "restart does not emit done");
	QTest::qWait(150);
	BT_CHECK(bt_until([&] {
		return (!ripple->property("running").toBool());
	}, 1000), "restarted flood finishes");
	BT_CHECK(done_spy.count() == 1, "done emitted once after restart");
	BT_CHECK(circle->property("radius").toReal() >= 500.0,
		"restarted radius >= 500");
	BT_CHECK(covers_point(circle, 400.0, 300.0, 0.0, 0.0),
		"restarted circle centred at (400, 300) covers (0, 0)");
	BT_CHECK(circle->property("color").value<QColor>() == c2,
		"restarted circle wears new colour");

	/* 2. clear() while running cancels without emitting done */
	done_spy.clear();
	ripple_start(ripple, 200.0, 150.0, c1, 300);
	QTest::qWait(20);
	ripple_clear(ripple);
	BT_CHECK(!ripple->property("visible").toBool(), "clear hides mid-flood");
	BT_CHECK(!ripple->property("running").toBool(), "clear stops running");
	QTest::qWait(100);
	BT_CHECK(done_spy.count() == 0, "clear mid-flood does not emit done");
}

int	main(int argc, char **argv)
{
	QGuiApplication			app(argc, argv);
	QQmlApplicationEngine	engine;
	QQuickWindow			*win;
	QQuickItem				*ripple;
	QQuickItem				*circle;

	qInstallMessageHandler(qt_count_warnings);
	engine.loadData(QByteArray(QML_HOST), QUrl("qrc:/huewire/motion/B10.qml"));
	BT_CHECK(!engine.rootObjects().isEmpty(), "B10 host QML loads");
	if (engine.rootObjects().isEmpty())
		return (bt_done());
	win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
	BT_CHECK(win != nullptr, "root object is a window");
	BT_CHECK(QTest::qWaitForWindowExposed(win), "window exposed");
	ripple = win->findChild<QQuickItem *>("ripple");
	BT_CHECK(ripple != nullptr, "ripple exists");
	BT_CHECK(ripple != nullptr && ripple->clip(), "ripple clips");
	BT_CHECK(ripple != nullptr && ripple->width() == 400.0
		&& ripple->height() == 300.0, "ripple fills 400x300 parent");
	circle = find_circle(ripple);
	BT_CHECK(circle != nullptr, "ripple holds a circle Rectangle");
	if (ripple != nullptr && circle != nullptr)
	{
		test_flood_and_clear(ripple, circle);
		test_restart_and_cancel(ripple, circle);
	}
	BT_CHECK(g_qt_warnings == 0, "no QML warning");
	return (bt_done());
}
