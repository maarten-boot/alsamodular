// Test shim: LD_PRELOAD into ams. Replaces file dialogs / message boxes
// (T_LOAD / T_SAVE give the file names), then after start:
//   default:        ModularSynth::loadColors and saveColors (T62)
//   T_ACTION=saveas: MainWindow::fileSaveAs, patch saved to T_SAVE (T64)
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>

QString QFileDialog::getOpenFileName(QWidget *, const QString &, const QString &,
        const QString &, QString *, QFileDialog::Options)
{ return QString::fromLocal8Bit(getenv("T_LOAD")); }

QString QFileDialog::getSaveFileName(QWidget *, const QString &, const QString &,
        const QString &, QString *, QFileDialog::Options)
{ return QString::fromLocal8Bit(getenv("T_SAVE")); }

static QMessageBox::StandardButton box(const char *kind, const QString &t)
{
    fprintf(stderr, "T_BOX %s: %s\n", kind, t.simplified().toUtf8().constData());
    return QMessageBox::Ok;
}
QMessageBox::StandardButton QMessageBox::warning(QWidget *, const QString &,
        const QString &t, StandardButtons, StandardButton) { return box("warning", t); }
QMessageBox::StandardButton QMessageBox::information(QWidget *, const QString &,
        const QString &t, StandardButtons, StandardButton) { return box("information", t); }

static void run()
{
    QTimer::singleShot(2500, [] {
        if (getenv("T_ACTION") && !strcmp(getenv("T_ACTION"), "saveas")) {
            for (QWidget *w : QApplication::allWidgets())
                if (!strcmp(w->metaObject()->className(), "MainWindow")) {
                    QMetaObject::invokeMethod(w, "fileSaveAs",
                            Qt::DirectConnection);
                    fprintf(stderr, "T_DONE\n");
                    fflush(stderr);
                    _exit(0);
                }
            fprintf(stderr, "T_ERR no MainWindow\n");
            _exit(2);
        }
        QObject *ms = nullptr;
        for (QWidget *w : QApplication::allWidgets())
            if (!strcmp(w->metaObject()->className(), "ModularSynth")) { ms = w; break; }
        if (!ms) { fprintf(stderr, "T_ERR no ModularSynth\n"); _exit(2); }
        if (getenv("T_LOAD") && *getenv("T_LOAD"))
            QMetaObject::invokeMethod(ms, "loadColors", Qt::DirectConnection);
        if (getenv("T_SAVE") && *getenv("T_SAVE"))
            QMetaObject::invokeMethod(ms, "saveColors", Qt::DirectConnection);
        fprintf(stderr, "T_DONE\n");
        fflush(stderr);
        _exit(0);
    });
}
Q_COREAPP_STARTUP_FUNCTION(run)
