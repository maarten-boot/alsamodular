// T71: Bit Grinder sample counter, old vs new. Build: g++ -O1 bitgrind-counter-sim.cpp
// old (shared counter) vs new (per voice + surplus cap) Part 1 of M_bitgrind
#include <cstdio>
#include <cstdlib>
#include <cmath>
const int RATE = 48000, N = 480000;
int main() {
  srand(1);
  // 1) poly 1, rate factor 0..1 (slider range, no CV): output must be identical
  long diff = 0;
  for (int run = 0; run < 50; run++) {
    float sr = (rand() % 1001) / 1000.0f, osc = 0, nsc = 0, ov = 0, nv = 0;
    for (int i = 0; i < N / 10; i++) {
      float in = sinf(i * 0.01f), cv = (rand() % 2001 - 1000) / 1000.0f, mod = 0.5f;
      float inc = (sr + cv * mod) * RATE; if (inc > RATE) inc = RATE; // keep factor <= 1
      osc += inc; if (osc < 0) osc = 0; if (osc > RATE) { osc -= RATE; ov = in; }
      nsc += inc; if (nsc < 0) nsc = 0; if (nsc > RATE) { nsc -= RATE; if (nsc > RATE) nsc = RATE; nv = in; }
      if (ov != nv) diff++;
    }
  }
  printf("poly 1, factor <= 1: %ld differing frames\n", diff);
  // 2) poly 2, rate 0.25: samples per voice over N frames (expected N/4 each)
  for (int pass = 0; pass < 2; pass++) {
    float shared = 0, sc[2] = {0, 0}; long cnt[2] = {0, 0};
    for (int i = 0; i < N; i++)
      for (int v = 0; v < 2; v++) {
        float &c = pass ? sc[v] : shared;
        c += 0.25f * RATE; if (c < 0) c = 0;
        if (c > RATE) { c -= RATE; if (pass && c > RATE) c = RATE; cnt[v]++; }
      }
    printf("poly 2, rate 0.25, %s: voice0 %ld, voice1 %ld samples (expect ~%d)\n", pass ? "new" : "old", cnt[0], cnt[1], N / 4);
  }
  // 3) rate factor 6 for 1 s, then 0.1 for 1 s: frames sampled in the second second
  for (int pass = 0; pass < 2; pass++) {
    float c = 0; long cnt = 0;
    for (int i = 0; i < 2 * RATE; i++) {
      c += (i < RATE ? 6.0f : 0.1f) * RATE; if (c < 0) c = 0;
      if (c > RATE) { c -= RATE; if (pass && c > RATE) c = RATE; if (i >= RATE) cnt++; }
    }
    printf("rate 6 then 0.1, %s: %ld samples in 2nd second (expect ~%d)\n", pass ? "new" : "old", cnt, RATE / 10);
  }
}
