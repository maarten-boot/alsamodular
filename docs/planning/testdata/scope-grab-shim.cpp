// T73: LD_PRELOAD into ams. After start, opens the window of every
// ScopeScreen (scope module config dialog) and saves a screenshot to
// $T_PNG.<n>.png, so the QGLWidget -> QOpenGLWidget change can be compared
// without clicks. Run under xvfb-run (Mesa) with a patch that has a scope;
// T_DELAY = ms before the grab (default 5000).
// Build: g++ -shared -fPIC $(pkg-config --cflags Qt5Widgets) \
//          scope-grab-shim.cpp $(pkg-config --libs Qt5Widgets) -o
//          scope-grab-shim.so
#include <QApplication>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void run()
{
  const char *d = getenv("T_DELAY"); // ms until patch loaded
  QTimer::singleShot(d ? atoi(d) : 5000, [] {
    for (QWidget *w : QApplication::allWidgets())
      if (!strcmp(w->metaObject()->className(), "ScopeScreen"))
        w->window()->show();
    QTimer::singleShot(1500, [] {
      int n = 0;
      for (QWidget *w : QApplication::allWidgets())
        if (!strcmp(w->metaObject()->className(), "ScopeScreen")) {
          QString f = QString("%1.%2.png")
                          .arg(QString::fromLocal8Bit(getenv("T_PNG")))
                          .arg(n++);
          bool ok = w->window()->grab().save(f);
          fprintf(stderr, "T_GRAB %s %s %dx%d\n", qPrintable(f),
                  ok ? "ok" : "FAIL", w->width(), w->height());
        }
      fprintf(stderr, "T_DONE %d\n", n);
      fflush(stderr);
    });
  });
}
Q_COREAPP_STARTUP_FUNCTION(run)
