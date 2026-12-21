#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

/* Built-in on-screen keyboard (Spec S35). PianoKeyboard draws the keys and
   turns mouse and computer-keyboard input into note on/off signals;
   KeyboardPanel adds the controls and sends the notes as ALSA sequencer
   events from its own client, connected to "ams in". */

#include <QHash>
#include <QRect>
#include <QVector>
#include <QWidget>
#include <alsa/asoundlib.h>

class QPushButton;
class QSpinBox;

class PianoKeyboard : public QWidget {
  Q_OBJECT

  public:
  explicit PianoKeyboard(QWidget *parent = 0);
  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;
  int baseNote() const { return base; }
  int noteAt(const QPoint &pos) const;
  Q_INVOKABLE QRect keyRect(int note) const; // also used by tests

  signals:
  void noteOn(int note);
  void noteOff(int note);
  void octaveStep(int delta);

  public slots:
  void setBaseNote(int note);
  void releaseAll();

  protected:
  void paintEvent(QPaintEvent *) override;
  void resizeEvent(QResizeEvent *) override;
  void mousePressEvent(QMouseEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void keyPressEvent(QKeyEvent *) override;
  void keyReleaseEvent(QKeyEvent *) override;
  void focusOutEvent(QFocusEvent *) override;
  void hideEvent(QHideEvent *) override;

  private:
  struct Key {
    int note;
    bool black;
    QRect rect;
  };
  int base;                // lowest note shown, always a C
  QVector<Key> keys;       // white keys first, then black keys
  int count[128];          // presses per note (mouse + computer keys)
  int mouseNote;           // note held by the mouse, -1 = none
  QHash<int, int> keyNote; // Qt key -> note it started

  void layoutKeys();
  void press(int note);
  void release(int note);
  static int keyOffset(int qtKey);
};

class KeyboardPanel : public QWidget {
  Q_OBJECT

  public:
  explicit KeyboardPanel(const QString &clientName, QWidget *parent = 0);
  ~KeyboardPanel();
  bool isConnected() const { return seq != 0; }
  PianoKeyboard *keyboard() const { return piano; }

  public slots:
  void allNotesOff();

  private slots:
  void sendNoteOn(int note);
  void sendNoteOff(int note);
  void octaveChanged(int octave);
  void channelChanged(int);
  void stepOctave(int delta);

  private:
  PianoKeyboard *piano;
  QSpinBox *octaveBox;
  QSpinBox *velocityBox;
  QSpinBox *channelBox;
  QPushButton *offButton;
  snd_seq_t *seq;
  int port;
  int sendChannel; // channel the held notes were sent on

  void openSeq(const QString &clientName);
  void send(snd_seq_event_t *ev);
};

#endif
