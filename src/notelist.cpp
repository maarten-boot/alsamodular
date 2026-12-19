#include "notelist.h"

NoteList::NoteList()
{
  nbNotesPressed = 0;
  for (int i = 0; i < NB_MIDI_NOTES; ++i){
    notesPressed[i] = false;
    next[i] = -1;
    prev[i] = -1;
  }
  first = -1;
  last = -1;
}

bool NoteList::hasNote(int note)
{
  return note >= 0 && note < NB_MIDI_NOTES && notesPressed[note];
}

void NoteList::pushNote(int note)
{
  // ALSA note numbers are 0..255; the list holds 0..128 (F36)
  if (note < 0 || note >= NB_MIDI_NOTES || notesPressed[note])
    return;
  notesPressed[note] = true;
  prev[note] = last;
  next[note] = -1;
  if (last == -1)
    first = note;
  else
    next[last] = note;
  last = note;
  nbNotesPressed++;
}

/* Unlink note from the doubly linked list. Was: deleting the first or
 * the last note wrote next[-1] / prev[-1] (F36). */
void NoteList::deleteNote(int note)
{
  if (!hasNote(note))
    return;
  notesPressed[note] = false;
  int p = prev[note], n = next[note];
  if (p != -1)
    next[p] = n;
  else
    first = n;
  if (n != -1)
    prev[n] = p;
  else
    last = p;
  prev[note] = -1;
  next[note] = -1;
  nbNotesPressed--;
}

void NoteList::reset()
{
  while (anyNotesPressed())
    deleteNote(lastNote());
}
