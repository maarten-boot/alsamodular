// T72: old QRegExp vs new QRegularExpression parse of quoted names in GUI
// tags (Tab, Frame, Parameter, PresetName) of ModularSynth::load().
// Build (Qt5 only, needs QRegExp):
//   g++ -fPIC $(pkg-config --cflags Qt5Core) quoted-rx-test.cpp \
//       $(pkg-config --libs Qt5Core) -o quoted-rx-test
// Run: ./quoted-rx-test <file.ams>...   (exit 0 = all lines equal)
#include <QFile>
#include <QRegExp>
#include <QRegularExpression>
#include <QTextStream>
#include <cstdio>

int main(int argc, char **argv)
{
  static const QRegularExpression quotedRx("\"([^\"]+)\"");
  int lines = 0, diffs = 0;
  for (int i = 1; i < argc; i++) {
    QFile f(argv[i]);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
      continue;
    QTextStream ts(&f);
    while (!ts.atEnd()) {
      QString qs = ts.readLine().trimmed();
      if (!qs.startsWith("Tab", Qt::CaseInsensitive) &&
          !qs.startsWith("Frame", Qt::CaseInsensitive) &&
          !qs.startsWith("Parameter", Qt::CaseInsensitive) &&
          !qs.startsWith("PresetName", Qt::CaseInsensitive))
        continue;
      lines++;
      QRegExp rx("\"([^\"]+)\"");
      int pos = rx.indexIn(qs);
      QString oldName, oldRest, newName, newRest;
      if (pos != -1) {
        oldName = rx.cap(1);
        oldRest = qs.mid(pos + rx.matchedLength()).trimmed();
      }
      const QRegularExpressionMatch qm = quotedRx.match(qs);
      if (qm.hasMatch()) {
        newName = qm.captured(1);
        newRest = qs.mid(qm.capturedEnd(0)).trimmed();
      }
      if ((pos != -1) != qm.hasMatch() || oldName != newName ||
          oldRest != newRest) {
        diffs++;
        fprintf(stderr, "DIFF %s: %s\n", argv[i], qPrintable(qs));
      }
    }
  }
  printf("lines %d diffs %d\n", lines, diffs);
  return diffs ? 1 : 0;
}
