#include <QFocusEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <string.h>

#include "pianokeyboard.h"
#include "synthdata.h"

/* Spec S35g: every pair >= 7:1 */
static const QColor WHITE_KEY(0xFF, 0xFF, 0xFF);
static const QColor BLACK_KEY(0x00, 0x00, 0x00);
static const QColor WHITE_PRESSED(0x1F, 0x4E, 0x9C);
static const QColor BLACK_PRESSED(0x8A, 0xB4, 0xF8);
static const QColor FOCUS_FRAME(0x1F, 0x4E, 0x9C);

enum {
  WANTED_WHITE_WIDTH = 24, // pixels; fewer octaves when narrower
  MIN_WHITE_WIDTH = 14,
  DEFAULT_BASE = 48, // C3
  DEFAULT_VELOCITY = 100
};

/* semitone -> is black key; white keys: index among the 7 per octave */
static const bool IS_BLACK[12] = {false, true,  false, true,  false, false,
                                  true,  false, true,  false, true,  false};
static const int WHITE_INDEX[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};

PianoKeyboard::PianoKeyboard(QWidget *parent)
    : QWidget(parent), base(DEFAULT_BASE), mouseNote(-1)
{
  memset(count, 0, sizeof(count));
  setFocusPolicy(Qt::StrongFocus);
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  setToolTip(tr("Click or play with the computer keyboard:\n"
                "Z S X D C V G B H N J M = C..B, "
                "Q 2 W 3 E R 5 T 6 Y 7 U = next octave, I 9 O 0 P above.\n"
                "Page Up / Page Down: octave."));
}

QSize PianoKeyboard::sizeHint() const { return QSize(7 * 4 * 24, 80); }

QSize PianoKeyboard::minimumSizeHint() const
{
  return QSize(7 * MIN_WHITE_WIDTH, 80);
}

void PianoKeyboard::layoutKeys()
{
  keys.clear();
  int whitesAvail = 0;
  for (int n = base; n < 128; ++n)
    if (!IS_BLACK[n % 12])
      ++whitesAvail;

  const int w = width();
  int nWhite = (w / WANTED_WHITE_WIDTH) / 7 * 7; // whole octaves
  if (nWhite < 7)
    nWhite = w / MIN_WHITE_WIDTH;
  if (nWhite > whitesAvail)
    nWhite = whitesAvail;
  if (nWhite < 1)
    return;

  const double ww = (double)w / nWhite;
  const int h = height() - 1;
  const int bh = h * 6 / 10;
  const double bw = ww * 0.6;

  int lastNote = base;
  for (int n = base, i = 0; n < 128 && i < nWhite; ++n)
    if (!IS_BLACK[n % 12]) {
      Key k = {
          n, false,
          QRect(QPoint((int)(i * ww), 0), QPoint((int)((i + 1) * ww) - 1, h))};
      keys.append(k);
      lastNote = n;
      ++i;
    }
  for (int n = base + 1; n < lastNote; ++n)
    if (IS_BLACK[n % 12]) {
      int i = (n / 12 - base / 12) * 7 + WHITE_INDEX[n % 12] + 1;
      int x = (int)(i * ww - bw / 2);
      Key k = {n, true, QRect(x, 0, (int)bw, bh)};
      keys.append(k);
    }
}

int PianoKeyboard::noteAt(const QPoint &pos) const
{
  // black keys lie on top of white ones: test them first
  for (int i = keys.size() - 1; i >= 0; --i)
    if (keys[i].black && keys[i].rect.contains(pos))
      return keys[i].note;
  for (int i = 0; i < keys.size(); ++i)
    if (!keys[i].black && keys[i].rect.contains(pos))
      return keys[i].note;
  return -1;
}

QRect PianoKeyboard::keyRect(int note) const
{
  for (int i = 0; i < keys.size(); ++i)
    if (keys[i].note == note)
      return keys[i].rect;
  return QRect();
}

void PianoKeyboard::paintEvent(QPaintEvent *)
{
  QPainter p(this);
  QFont f = font();
  f.setPointSizeF(f.pointSizeF() * 0.8);
  p.setFont(f);

  for (int i = 0; i < keys.size(); ++i) {
    const Key &k = keys[i];
    if (k.black)
      continue;
    const bool down = count[k.note] > 0;
    p.fillRect(k.rect, down ? WHITE_PRESSED : WHITE_KEY);
    p.setPen(BLACK_KEY);
    p.drawRect(k.rect);
    if (k.note % 12 == 0) {
      p.setPen(down ? WHITE_KEY : BLACK_KEY);
      p.drawText(k.rect.adjusted(0, 0, 0, -3),
                 Qt::AlignHCenter | Qt::AlignBottom,
                 QString("C%1").arg(k.note / 12 - 1));
    }
  }
  for (int i = 0; i < keys.size(); ++i) {
    const Key &k = keys[i];
    if (!k.black)
      continue;
    p.fillRect(k.rect, count[k.note] > 0 ? BLACK_PRESSED : BLACK_KEY);
    p.setPen(BLACK_KEY);
    p.drawRect(k.rect);
  }
  if (hasFocus()) {
    p.setPen(QPen(FOCUS_FRAME, 2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(rect().adjusted(1, 1, -1, -1));
  }
}

void PianoKeyboard::resizeEvent(QResizeEvent *) { layoutKeys(); }

void PianoKeyboard::press(int note)
{
  if (note < 0 || note > 127)
    return;
  if (count[note]++ == 0) {
    emit noteOn(note);
    update(keyRect(note));
  }
}

void PianoKeyboard::release(int note)
{
  if (note < 0 || note > 127 || count[note] == 0)
    return;
  if (--count[note] == 0) {
    emit noteOff(note);
    update(keyRect(note));
  }
}

void PianoKeyboard::releaseAll()
{
  for (int n = 0; n < 128; ++n)
    if (count[n] > 0) {
      count[n] = 0;
      emit noteOff(n);
    }
  mouseNote = -1;
  keyNote.clear();
  update();
}

void PianoKeyboard::setBaseNote(int note)
{
  if (note < 0)
    note = 0;
  if (note > 120)
    note = 120;
  note -= note % 12;
  if (note == base)
    return;
  releaseAll();
  base = note;
  layoutKeys();
  update();
}

void PianoKeyboard::mousePressEvent(QMouseEvent *ev)
{
  if (ev->button() != Qt::LeftButton) {
    QWidget::mousePressEvent(ev);
    return;
  }
  release(mouseNote);
  mouseNote = noteAt(ev->pos());
  press(mouseNote);
}

void PianoKeyboard::mouseMoveEvent(QMouseEvent *ev)
{
  if (!(ev->buttons() & Qt::LeftButton))
    return;
  int n = noteAt(ev->pos());
  if (n == mouseNote)
    return;
  release(mouseNote);
  mouseNote = n;
  press(mouseNote);
}

void PianoKeyboard::mouseReleaseEvent(QMouseEvent *ev)
{
  if (ev->button() != Qt::LeftButton) {
    QWidget::mouseReleaseEvent(ev);
    return;
  }
  release(mouseNote);
  mouseNote = -1;
}

/* offset from the base C, -1 = not a note key (Spec S35d) */
int PianoKeyboard::keyOffset(int qtKey)
{
  switch (qtKey) {
  case Qt::Key_Z:
    return 0;
  case Qt::Key_S:
    return 1;
  case Qt::Key_X:
    return 2;
  case Qt::Key_D:
    return 3;
  case Qt::Key_C:
    return 4;
  case Qt::Key_V:
    return 5;
  case Qt::Key_G:
    return 6;
  case Qt::Key_B:
    return 7;
  case Qt::Key_H:
    return 8;
  case Qt::Key_N:
    return 9;
  case Qt::Key_J:
    return 10;
  case Qt::Key_M:
    return 11;
  case Qt::Key_Q:
    return 12;
  case Qt::Key_2:
    return 13;
  case Qt::Key_W:
    return 14;
  case Qt::Key_3:
    return 15;
  case Qt::Key_E:
    return 16;
  case Qt::Key_R:
    return 17;
  case Qt::Key_5:
    return 18;
  case Qt::Key_T:
    return 19;
  case Qt::Key_6:
    return 20;
  case Qt::Key_Y:
    return 21;
  case Qt::Key_7:
    return 22;
  case Qt::Key_U:
    return 23;
  case Qt::Key_I:
    return 24;
  case Qt::Key_9:
    return 25;
  case Qt::Key_O:
    return 26;
  case Qt::Key_0:
    return 27;
  case Qt::Key_P:
    return 28;
  default:
    return -1;
  }
}

void PianoKeyboard::keyPressEvent(QKeyEvent *ev)
{
  if (ev->modifiers() &
      (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
    QWidget::keyPressEvent(ev);
    return;
  }
  if (ev->key() == Qt::Key_PageUp || ev->key() == Qt::Key_PageDown) {
    if (!ev->isAutoRepeat())
      emit octaveStep(ev->key() == Qt::Key_PageUp ? 1 : -1);
    return;
  }
  const int off = keyOffset(ev->key());
  if (off < 0) {
    QWidget::keyPressEvent(ev);
    return;
  }
  if (ev->isAutoRepeat() || keyNote.contains(ev->key()))
    return;
  const int note = base + off;
  if (note > 127)
    return;
  keyNote.insert(ev->key(), note);
  press(note);
}

void PianoKeyboard::keyReleaseEvent(QKeyEvent *ev)
{
  if (ev->isAutoRepeat())
    return;
  QHash<int, int>::iterator it = keyNote.find(ev->key());
  if (it == keyNote.end()) {
    QWidget::keyReleaseEvent(ev);
    return;
  }
  const int note = it.value();
  keyNote.erase(it);
  release(note);
}

void PianoKeyboard::focusOutEvent(QFocusEvent *ev)
{
  // keys released while unfocused never reach us (Spec S35f)
  if (!keyNote.isEmpty()) {
    QHash<int, int> held = keyNote;
    keyNote.clear();
    for (QHash<int, int>::const_iterator it = held.constBegin();
         it != held.constEnd(); ++it)
      release(it.value());
  }
  QWidget::focusOutEvent(ev);
  update();
}

void PianoKeyboard::hideEvent(QHideEvent *ev)
{
  releaseAll();
  QWidget::hideEvent(ev);
}

KeyboardPanel::KeyboardPanel(const QString &clientName, QWidget *parent)
    : QWidget(parent), seq(0), port(-1), sendChannel(0)
{
  QVBoxLayout *vbox = new QVBoxLayout(this);
  vbox->setContentsMargins(4, 2, 4, 4);
  vbox->setSpacing(2);
  QHBoxLayout *controls = new QHBoxLayout();
  vbox->addLayout(controls);

  octaveBox = new QSpinBox();
  octaveBox->setRange(-1, 8);
  octaveBox->setPrefix("C");
  octaveBox->setValue(DEFAULT_BASE / 12 - 1);
  octaveBox->setToolTip(tr("Lowest C shown (Page Up / Page Down)"));
  QLabel *l = new QLabel(tr("&Octave"));
  l->setBuddy(octaveBox);
  controls->addWidget(l);
  controls->addWidget(octaveBox);

  velocityBox = new QSpinBox();
  velocityBox->setRange(1, 127);
  velocityBox->setValue(DEFAULT_VELOCITY);
  l = new QLabel(tr("&Velocity"));
  l->setBuddy(velocityBox);
  controls->addWidget(l);
  controls->addWidget(velocityBox);

  channelBox = new QSpinBox();
  channelBox->setRange(1, 16);
  channelBox->setValue(1);
  l = new QLabel(tr("C&hannel"));
  l->setBuddy(channelBox);
  controls->addWidget(l);
  controls->addWidget(channelBox);

  offButton = new QPushButton(tr("&All notes off"));
  controls->addWidget(offButton);
  controls->addStretch(1);

  piano = new PianoKeyboard();
  vbox->addWidget(piano);

  connect(piano, SIGNAL(noteOn(int)), this, SLOT(sendNoteOn(int)));
  connect(piano, SIGNAL(noteOff(int)), this, SLOT(sendNoteOff(int)));
  connect(piano, SIGNAL(octaveStep(int)), this, SLOT(stepOctave(int)));
  connect(octaveBox, SIGNAL(valueChanged(int)), this, SLOT(octaveChanged(int)));
  connect(channelBox, SIGNAL(valueChanged(int)), this,
          SLOT(channelChanged(int)));
  connect(offButton, SIGNAL(clicked()), this, SLOT(allNotesOff()));

  openSeq(clientName);
  if (!seq) {
    setEnabled(false);
    setToolTip(tr("No ALSA sequencer: keyboard not available"));
  }
}

KeyboardPanel::~KeyboardPanel()
{
  piano->releaseAll();
  if (seq)
    snd_seq_close(seq);
}

void KeyboardPanel::openSeq(const QString &clientName)
{
  if (!synthdata || !synthdata->seq_handle || synthdata->midi_in_port < 0)
    return;
  if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_OUTPUT, 0) < 0) {
    seq = 0;
    return;
  }
  snd_seq_set_client_name(seq, clientName.toLatin1().constData());
  port = snd_seq_create_simple_port(
      seq, "keyboard", SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
      SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
  const int ams = snd_seq_client_id(synthdata->seq_handle);
  if (port < 0 ||
      snd_seq_connect_to(seq, port, ams, synthdata->midi_in_port) < 0) {
    qWarning("%s",
             tr("Keyboard: could not connect to ams in").toUtf8().constData());
    snd_seq_close(seq);
    seq = 0;
  }
}

void KeyboardPanel::send(snd_seq_event_t *ev)
{
  if (!seq)
    return;
  snd_seq_ev_set_source(ev, port);
  snd_seq_ev_set_subs(ev);
  snd_seq_ev_set_direct(ev);
  snd_seq_event_output_direct(seq, ev);
}

void KeyboardPanel::sendNoteOn(int note)
{
  snd_seq_event_t ev;
  snd_seq_ev_clear(&ev);
  snd_seq_ev_set_noteon(&ev, sendChannel, note, velocityBox->value());
  send(&ev);
}

void KeyboardPanel::sendNoteOff(int note)
{
  snd_seq_event_t ev;
  snd_seq_ev_clear(&ev);
  snd_seq_ev_set_noteoff(&ev, sendChannel, note, 0);
  send(&ev);
}

void KeyboardPanel::allNotesOff()
{
  piano->releaseAll();
  snd_seq_event_t ev;
  snd_seq_ev_clear(&ev);
  snd_seq_ev_set_controller(&ev, sendChannel, 123, 0);
  send(&ev);
}

void KeyboardPanel::octaveChanged(int octave)
{
  piano->setBaseNote((octave + 1) * 12);
}

void KeyboardPanel::channelChanged(int)
{
  piano->releaseAll(); // note offs go out on the old channel
  sendChannel = channelBox->value() - 1;
}

void KeyboardPanel::stepOctave(int delta)
{
  octaveBox->setValue(octaveBox->value() + delta);
}
