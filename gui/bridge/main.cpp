/* gui/bridge/main.cpp: huewire-window. Opens the session, then the QML
** window: a layer-shell drawer where there is one, else a plain window.
** gui/bridge/CONTRACT.md */
#include "session_bridge.h"
#include "theme_model.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickWindow>
#include <QString>
#include <QUrl>
#include <QVariantMap>

#include <cstdio>
#include <cstring>

#ifdef HW_LAYER_SHELL
# include <LayerShellQt/Window>
#endif

#define EXIT_USAGE 2
#define EXIT_REFUSED 4

/* the window as a drawer on the right edge of the active screen (the
** compositor's choice, not Qt's primary, which is whichever output came
** first), overlaying the desktop and taking the keyboard; the caller
** shows it afterwards */
static void	make_drawer(QQuickWindow *window)
{
#ifdef HW_LAYER_SHELL
	LayerShellQt::Window	*shell;

	shell = LayerShellQt::Window::get(window);
	shell->setLayer(LayerShellQt::Window::LayerOverlay);
	shell->setAnchors(LayerShellQt::Window::Anchors(
		LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
		| LayerShellQt::Window::AnchorRight));
	shell->setKeyboardInteractivity(
		LayerShellQt::Window::KeyboardInteractivityExclusive);
	shell->setScope("huewire");
	shell->setWantsToBeOnActiveScreen(true);
#else
	(void)window;
#endif
}

int	main(int argc, char **argv)
{
	QGuiApplication			app(argc, argv);
	Session					session;
	QQmlApplicationEngine	engine;
	QQuickWindow			*window;
	bool					plain;
	bool					check;
	bool					drawer;
	int						warnings;
	t_err					e;

	/* 1. the options */
	plain = false;
	check = false;
	for (int i = 1; i < argc; i++)
	{
		if (std::strcmp(argv[i], "--window") == 0)
			plain = true;
		else if (std::strcmp(argv[i], "--check") == 0)
			check = true;
		else
		{
			std::fputs("usage: huewire-window [--window] [--check]\n", stderr);
			return (EXIT_USAGE);
		}
	}
	/* 2. the session: a refusal is one line on stderr */
	e = session.open();
	if (e != ERR_OK)
	{
		std::fprintf(stderr, "%s\n", session.status().toUtf8().constData());
		return (EXIT_REFUSED);
	}
	ThemeModel	themes(session.browse());
	/* 3. Main.qml, counting what QML warns about while it loads */
	warnings = 0;
	QObject::connect(&engine, &QQmlApplicationEngine::warnings,
		[&warnings](const QList<QQmlError> &list)
		{ warnings += int(list.size()); });
	QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
		[&warnings](const QUrl &) { warnings++; });
	QObject::connect(&session, &Session::finished, &app,
		&QCoreApplication::quit);
	QObject::connect(&session, &Session::marked, &themes,
		&ThemeModel::markChanged);
	engine.setInitialProperties(QVariantMap{
		{"session", QVariant::fromValue(static_cast<QObject *>(&session))},
		{"themes", QVariant::fromValue(static_cast<QObject *>(&themes))}});
	engine.load(QUrl("qrc:/huewire/Main.qml"));
	app.processEvents();
	window = nullptr;
	if (!engine.rootObjects().isEmpty())
		window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
	if (window == nullptr || warnings != 0)
		return (1);
	/* 4. which window: the drawer needs a Wayland compositor */
	drawer = false;
#ifdef HW_LAYER_SHELL
	drawer = (!plain && app.platformName() == "wayland");
#else
	(void)plain;	/* no layer shell: always a plain window */
#endif
	if (check)
	{
		std::printf("window: %s\nthemes: %d\n",
			drawer ? "layer-shell" : "plain", session.count());
		return (0);
	}
	if (drawer)
		make_drawer(window);
	window->show();
	return (app.exec());
}
