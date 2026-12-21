// T75/T76: LD_PRELOAD into ams. Drives the built-in keyboard (Spec S35)
// with synthetic events, without clicks, after T_DELAY ms (default 4000):
//   mouse press/release on C4, drag C4 -> E4 -> G4, computer keys Z and Q,
//   Page Up then Z, hold X, View > Keyboard off (hide) and on (show).
// Prints T_* lines; writes a screenshot to $T_PNG if set.
// Build:
//   g++ -shared -fPIC $(pkg-config --cflags Qt5Widgets) keyboard-shim.cpp \
//       $(pkg-config --libs Qt5Widgets) -o keyboard-shim.so
#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

static QWidget *find(const char *cls)
{
  for (QWidget *w : QApplication::allWidgets())
    if (!strcmp(w->metaObject()->className(), cls))
      return w;
  return nullptr;
}

static QPoint keyCenter(QWidget *kb, int note)
{
  QRect r;
  QMetaObject::invokeMethod(kb, "keyRect", Qt::DirectConnection,
                            Q_RETURN_ARG(QRect, r), Q_ARG(int, note));
  return r.isNull() ? QPoint(-1, -1) : QPoint(r.center().x(), r.bottom() - 5);
}

static void mouse(QWidget *w, QEvent::Type t, QPoint p, Qt::MouseButtons b)
{
  QMouseEvent ev(t, p, w->mapToGlobal(p), Qt::LeftButton, b, Qt::NoModifier);
  QApplication::sendEvent(w, &ev);
}

static void key(QWidget *w, QEvent::Type t, int k,
                Qt::KeyboardModifiers m = Qt::NoModifier)
{
  QKeyEvent ev(t, k, m);
  QApplication::sendEvent(w, &ev);
}

static void step(int ms, std::function<void()> f) { QTimer::singleShot(ms, f); }

static void run()
{
  const char *d = getenv("T_DELAY");
  step(d ? atoi(d) : 4000, [] {
    QWidget *kb = find("PianoKeyboard");
    if (!kb) {
      fprintf(stderr, "T_NOKEYBOARD\n");
      return;
    }
    fprintf(stderr, "T_KEYBOARD visible=%d enabled=%d size=%dx%d\n",
            kb->isVisible(), kb->isEnabled(), kb->width(), kb->height());
    kb->setFocus();
    QPoint c4 = keyCenter(kb, 60), e4 = keyCenter(kb, 64),
           g4 = keyCenter(kb, 67);
    fprintf(stderr, "T_STEP mouse C4\n");
    mouse(kb, QEvent::MouseButtonPress, c4, Qt::LeftButton);
    step(400, [=] {
      mouse(kb, QEvent::MouseButtonRelease, c4, Qt::NoButton);
      fprintf(stderr, "T_STEP drag C4 E4 G4\n");
      mouse(kb, QEvent::MouseButtonPress, c4, Qt::LeftButton);
      mouse(kb, QEvent::MouseMove, e4, Qt::LeftButton);
      mouse(kb, QEvent::MouseMove, g4, Qt::LeftButton);
      mouse(kb, QEvent::MouseButtonRelease, g4, Qt::NoButton);
      fprintf(stderr, "T_STEP keys Z Q\n");
      key(kb, QEvent::KeyPress, Qt::Key_Z);
      key(kb, QEvent::KeyPress, Qt::Key_Q);
      if (getenv("T_PNG"))
        kb->window()->grab().save(QString::fromLocal8Bit(getenv("T_PNG")));
      key(kb, QEvent::KeyRelease, Qt::Key_Z);
      key(kb, QEvent::KeyRelease, Qt::Key_Q);
      fprintf(stderr, "T_STEP PageUp Z\n");
      key(kb, QEvent::KeyPress, Qt::Key_PageUp);
      key(kb, QEvent::KeyPress, Qt::Key_Z);
      key(kb, QEvent::KeyRelease, Qt::Key_Z);
      fprintf(stderr, "T_STEP hold X then hide\n");
      key(kb, QEvent::KeyPress, Qt::Key_X);
      QMainWindow *mw = qobject_cast<QMainWindow *>(kb->window());
      QAction *act = nullptr;
      for (QAction *a : mw->findChildren<QAction *>())
        if (a->text() == "&Keyboard")
          act = a;
      if (!act) {
        fprintf(stderr, "T_NOACTION\n");
        return;
      }
      fprintf(stderr, "T_ACTION checked=%d shortcut=%s\n", act->isChecked(),
              qPrintable(act->shortcut().toString()));
      act->trigger();
      QApplication::processEvents();
      fprintf(stderr, "T_HIDDEN visible=%d checked=%d\n", kb->isVisible(),
              act->isChecked());
      act->trigger();
      QApplication::processEvents();
      fprintf(stderr, "T_SHOWN visible=%d\n", kb->isVisible());
      fprintf(stderr, "T_DONE\n");
      fflush(stderr);
    });
  });
}
Q_COREAPP_STARTUP_FUNCTION(run)
