/* tests/gui/qml/qml_test.h: helpers for the gui/qml tests (gui/qml/
** CONTRACT.md): the bridge tests' root, snapshot and wait helpers, and
** the window of qrc:/huewire/Main.qml over a real Session and
** ThemeModel. Plain main(), as the bridge tests. */
#ifndef QML_TEST_H
# define QML_TEST_H

# include "../bridge/bridge_test.h"

# include <QGuiApplication>
# include <QQmlApplicationEngine>
# include <QQuickWindow>
# include <QVariantMap>

# include <memory>

# define QT_TARGETS "\"ghostty\", \"tmux\", \"mako\", \"nvim\", \"kde\", " \
	"\"yazi\""

static int	g_qt_warnings;

static inline void	qt_count_warnings(QtMsgType type, const QMessageLogContext &,
				const QString &msg)
{
	if (type == QtDebugMsg || type == QtInfoMsg)
		return ;
	fprintf(stderr, "qt: %s\n", qPrintable(msg));
	g_qt_warnings++;
}

/* bt_snapshot without QML's own cache (named after the program) */
static inline t_snap	qt_snapshot(const QString &root)
{
	t_snap	snap = bt_snapshot(root);

	for (const QString &key : snap.keys())
		if (key.startsWith("cache/"))
			snap.remove(key);
	return (snap);
}

/* the themes every test lists */
static inline void	qt_themes(const QString &tmp)
{
	QString	share = tmp + "/share";

	bt_theme(share, "alpha-start", "#101418", "#d8dee9", "#4c78a8");
	bt_theme(share, "beta-target", "#1c1814", "#e8e0d8", "#59a14f");
	bt_theme(share, "gamma-other", "#f4f4f0", "#202020", "#2050a0");
	bt_theme(share, "delta-last", "#201020", "#f0e0f0", "#a050a0");
}

/* a root as HOME and every XDG_* with the config and theme saved */
static inline QString	qt_root(const QString &tmp, const char *name,
							const QString &saved)
{
	QString	root = tmp + "/" + name;

	bt_env(root, tmp + "/share");
	bt_config(root, QT_TARGETS, saved);
	return (root);
}

/* every theme's name in browse order */
static inline QStringList	qt_names(const QString &tmp)
{
	QStringList	names;
	t_session	s;
	BtLog		log;

	qt_root(tmp, "probe", "");
	BT_CHECK(session_open(&s, &log.log) == ERR_OK, "probe session_open");
	for (uint32_t i = 0; i < s.browse.count; i++)
		names << QString::fromUtf8(s.browse.entry[i].item.name);
	session_close(&s);
	BT_CHECK(names.size() == 4, "four themes listed");
	return (names);
}

/* one window over the session: Session::open and Main.qml's root, shown
** and active, and (unless wait_in is false) its in over: `entered` true,
** so keys aren't dropped (g-16); the keys go to it with QTest */
struct QtWindow
{
	Session							session;
	std::unique_ptr<ThemeModel>		themes;
	QQmlApplicationEngine			engine;
	QQuickWindow					*window;
	QSignalSpy						quit;

	explicit QtWindow(bool wait_in = true)
		: window(nullptr), quit(&engine, &QQmlApplicationEngine::quit)
	{
		BT_CHECK(session.open() == ERR_OK, "Session::open");
		themes.reset(new ThemeModel(session.browse()));
		QObject::connect(&session, &Session::marked, themes.get(),
			&ThemeModel::markChanged);
		engine.setInitialProperties(QVariantMap{
			{"session", QVariant::fromValue(
				static_cast<QObject *>(&session))},
			{"themes", QVariant::fromValue(
				static_cast<QObject *>(themes.get()))}});
		engine.load(QUrl("qrc:/huewire/Main.qml"));
		BT_CHECK(!engine.rootObjects().isEmpty(), "Main.qml loads");
		if (engine.rootObjects().isEmpty())
			return ;
		window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
		window->show();
		BT_CHECK(QTest::qWaitForWindowExposed(window), "window exposed");
		window->requestActivate();
		BT_CHECK(QTest::qWaitForWindowActive(window), "window active");
		if (wait_in)
			BT_CHECK(bt_until([this] {
				return (window->property("entered").toBool()); }, 3000),
				"the in is over (entered)");
	}

	int current() const
	{
		return (window->property("currentIndex").toInt());
	}

	void key(Qt::Key k)
	{
		QTest::keyClick(window, k);
	}

	bool quit_seen(int ms)
	{
		return (bt_until([this] { return (quit.count() > 0); }, ms));
	}
};

/* what sys/session alone leaves in a root of its own (saved: names[0]):
** what(session, theme index, log) */
typedef std::function<void(const t_session *, uint32_t, t_apply_log *)>
	t_qt_direct;

static inline t_snap	qt_direct(const QString &tmp, const char *name,
							const QString &saved, uint32_t idx,
							const t_qt_direct &what)
{
	QString		root = qt_root(tmp, name, saved);
	t_session	s;
	BtLog		log;

	BT_CHECK(session_open(&s, &log.log) == ERR_OK, "direct session_open");
	what(&s, idx, &log.log);
	session_close(&s);
	return (qt_snapshot(root));
}

/* what differs between two snapshots, on stderr, for a failed check */
static inline bool	qt_equal(const t_snap &a, const t_snap &b)
{
	if (a == b)
		return (true);
	for (auto it = a.begin(); it != a.end(); ++it)
		if (b.value(it.key()) != it.value())
			fprintf(stderr, "differs: %s\n", qPrintable(it.key()));
	for (auto it = b.begin(); it != b.end(); ++it)
		if (!a.contains(it.key()))
			fprintf(stderr, "only in the second: %s\n", qPrintable(it.key()));
	return (false);
}

/* a snapshot without the record: the files alone */
static inline t_snap	qt_files(t_snap snap)
{
	snap.remove("record");
	return (snap);
}

#endif
