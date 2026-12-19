// T70: NoteList random test. Build: g++ -fsanitize=address,undefined -Isrc notelist-test.cpp src/notelist.cpp
// random push/delete vs std::list reference; checks lastNote() order
#include "notelist.h"
#ifndef RUNS
#define RUNS 2000
#endif
#include <cstdio>
#include <cstdlib>
#include <list>
#include <algorithm>
int main() {
  srand(7); long bad = 0, ops = 0;
  for (int run = 0; run < RUNS; run++) {
    NoteList nl; std::list<int> ref;
    for (int k = 0; k < 200; k++, ops++) {
      int n = rand() % 12 + 60;            // few notes: many repeats
      if (rand() % 50 == 0) n = 128;        // top index
      if (rand() % 2) { if (std::find(ref.begin(), ref.end(), n) == ref.end()) ref.push_back(n); nl.pushNote(n); }
      else { ref.remove(n); nl.deleteNote(n); }
      int want = ref.empty() ? -1 : ref.back();
      if (nl.lastNote() != want || nl.anyNotesPressed() != !ref.empty()) bad++;
    }
    nl.reset(); if (nl.anyNotesPressed()) bad++;
  }
  NoteList x; x.pushNote(200); x.pushNote(-3); x.deleteNote(200);
  printf("%ld ops, %ld mismatches, out-of-range last=%d\n", ops, bad, x.lastNote());
}
