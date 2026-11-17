/* tests/gui/bridge/bridge_test.h: helpers for the gui/bridge tests
** (gui/bridge/CONTRACT.md): a root folder as HOME and every XDG_*, with
** HUEWIRE_RECORD, written themes and config, and a snapshot of every file
** under the root. Plain main(), not a QtTest class: tests/ has no moc. */
#ifndef BRIDGE_TEST_H
# define BRIDGE_TEST_H

# include <cstdio>
# include <cstdlib>
# include <cstring>
# include "gui/bridge/session_bridge.h"
# include "gui/bridge/theme_model.h"

# include <QCoreApplication>
# include <QDir>
# include <QDirIterator>
# include <QElapsedTimer>
# include <QFile>
# include <QMap>
# include <QSignalSpy>
# include <QString>
# include <QTemporaryDir>
# include <QTest>

# include <functional>

extern "C" {
# include "core/text/text.h"
}

typedef QMap<QString, QByteArray> t_snap;

/* checks and skips as tests/lib/hwtest.h's (which is C only): exit 0 =
** pass, 77 = skipped, else fail */
static int	g_bt_failed;

# define BT_CHECK(cond, msg) bt_check_at((cond), (msg), __FILE__, __LINE__)

static inline void	bt_check_at(bool ok, const char *msg, const char *file,
						int line)
{
	if (ok)
		return ;
	fprintf(stderr, "%s:%d: FAIL: %s\n", file, line, msg);
	g_bt_failed++;
}

static inline void	bt_skip(const char *msg)
{
	printf("skipped: %s\n", msg);
	exit(77);
}

static inline int	bt_done(void)
{
	if (g_bt_failed)
		fprintf(stderr, "%d check(s) failed\n", g_bt_failed);
	return (g_bt_failed != 0);
}

static inline void	bt_write(const QString &path, const QByteArray &text)
{
	QFile	f(path);

	QDir().mkpath(QFileInfo(path).absolutePath());
	if (!f.open(QIODevice::WriteOnly) || f.write(text) != text.size())
	{
		fprintf(stderr, "test setup: cannot write %s\n", qPrintable(path));
		exit(2);
	}
}

static inline QByteArray	bt_read(const QString &path)
{
	QFile	f(path);

	if (!f.open(QIODevice::ReadOnly))
		return (QByteArray());
	return (f.readAll());
}

/* root as HOME and every XDG_*; the record file is root/record; themes
** are searched in dirs (XDG_DATA_DIRS) */
static inline void	bt_env(const QString &root, const QString &dirs)
{
	static const char *const	vars[] = {"HOME", "XDG_CONFIG_HOME",
		"XDG_DATA_HOME", "XDG_STATE_HOME", "XDG_CACHE_HOME",
		"XDG_RUNTIME_DIR", "HUEWIRE_RECORD"};
	static const char *const	subs[] = {"home", "config", "data", "state",
		"cache", "runtime", "record"};

	for (size_t i = 0; i < sizeof(vars) / sizeof(vars[0]); i++)
	{
		if (std::strcmp(subs[i], "record") != 0)
			QDir().mkpath(root + "/" + subs[i]);
		qputenv(vars[i], (root + "/" + subs[i]).toUtf8());
	}
	QFile::setPermissions(root + "/runtime", QFileDevice::ReadOwner
		| QFileDevice::WriteOwner | QFileDevice::ExeOwner);
	qputenv("XDG_DATA_DIRS", dirs.toUtf8());
	qunsetenv("DBUS_SESSION_BUS_ADDRESS");
}

/* the config and the saved theme ("" for none) of a root */
static inline void	bt_config(const QString &root, const QString &targets,
						const QString &saved)
{
	bt_write(root + "/config/huewire/config.toml",
		("targets = [" + targets + "]\n").toUtf8());
	if (!saved.isEmpty())
		bt_write(root + "/state/huewire/state",
			("theme " + saved + "\n").toUtf8());
}

/* one theme file: a background, a foreground and a blue */
static inline void	bt_theme(const QString &dir, const QString &name,
						const QString &bg, const QString &fg,
						const QString &blue)
{
	bt_write(dir + "/ghostty/themes/" + name,
		("background = " + bg + "\nforeground = " + fg
		+ "\npalette = 4=" + blue + "\n").toUtf8());
}

/* every file under root (but QML's own cache) by relative path, with
** root replaced by <ROOT> in the bytes */
static inline t_snap	bt_snapshot(const QString &root)
{
	t_snap			snap;
	QDirIterator	it(root, QDir::Files, QDirIterator::Subdirectories);

	while (it.hasNext())
	{
		QString	rel = QDir(root).relativeFilePath(it.next());

		if (rel.startsWith("cache/huewire-window"))
			continue ;
		snap[rel] = bt_read(it.filePath()).replace(root.toUtf8(), "<ROOT>");
	}
	return (snap);
}

/* the two snapshots hold the same files with the same bytes */
static inline void	bt_same(const t_snap &a, const t_snap &b,
						const char *label)
{
	bool	ok = (a.keys() == b.keys());

	if (!ok)
		fprintf(stderr, "%s: files differ: %d vs %d\n", label,
			int(a.size()), int(b.size()));
	for (auto it = a.begin(); ok && it != a.end(); ++it)
		if (it.value() != b.value(it.key()))
		{
			fprintf(stderr, "%s: %s differs\n", label, qPrintable(it.key()));
			ok = false;
		}
	BT_CHECK(ok, label);
}

/* wait, in the event loop, until pred holds or ms pass */
static inline bool	bt_until(const std::function<bool()> &pred, int ms)
{
	QElapsedTimer	t;

	t.start();
	while (!pred() && t.elapsed() < ms)
		QTest::qWait(5);
	return (pred());
}

/* a log over buffers of its own, for a direct sys/session call */
struct BtLog
{
	char		out[16384];
	char		err[4096];
	t_apply_log	log;

	BtLog()
	{
		out[0] = '\0';
		err[0] = '\0';
		log.out = text_init(out, sizeof(out));
		log.err = text_init(err, sizeof(err));
		log.reload_failed = false;
	}
};

#endif
