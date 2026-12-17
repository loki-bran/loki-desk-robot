/* harness.c - host proof for loki_brain.h
   Drives pet-only input for 10 s at 50 Hz, six seeds, three modes.
   Mode 0 = learning off (control), 1 = atech per-step depression (the bug),
   2 = per-spike gating (the fix).
   Prints: happy share in first 2 s, happy share in last 2 s, mood spike
   count in the final 5 s, and the face at the end.
*/
#include <stdio.h>
#include <stdlib.h>
#include "loki_brain.h"

static unsigned rs;
static unsigned xr(void){ rs ^= rs<<13; rs ^= rs>>17; rs ^= rs<<5; return rs; }
static float fr(void){ return (xr() & 0xffffff) / 16777216.0f; }

static int run(int mode, unsigned seed) {
  LokiBrain b;
  const int steps = 500;            /* 10 s at 50 Hz */
  int t, i, nextPet = 0, switches = 0, prevFace;
  int h0 = 0, m0 = 0, h1 = 0, m1 = 0, last5 = 0;

  lb_reset(&b, mode);
  prevFace = b.face;
  rs = seed ? seed*2654435761u : 2463534242u;
  for (i = 0; i < 6*LB_N_IN; i++) ((float*)&b.w)[i] += (fr()-0.5f)*0.06f;

  for (t = 0; t < steps; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* one hand near, petting steadily at 8 Hz */
    if (t >= nextPet) {
      in[LB_IN_PET] = 1.0f; in[LB_IN_NEAR] = 1.0f;
      nextPet = t + 4 + (int)(fr()*5.0f);   /* 6.5-10 Hz, jittered per seed */
    }
    b.quietMs = 0;                  /* the hand is here */

    {
      int beforeM = b.moodSpikes, beforeH = b.happySpikes;
      lb_step(&b, in);
      if (b.face != prevFace) { switches++; prevFace = b.face; }
      if (t < 100) { m0 += b.moodSpikes - beforeM; h0 += b.happySpikes - beforeH; }
      if (t >= 400) { m1 += b.moodSpikes - beforeM; h1 += b.happySpikes - beforeH; }
      if (t >= 250) last5 += b.moodSpikes - beforeM;
    }
  }

  printf("seed %2u  mode %d  happy %3d/%-3d  face %d  switches %2d  per-neuron H%d C%d L%d X%d S%d F%d\n",
         seed, mode, h1, m1, b.face, switches,
         b.spikes[LB_HAPPY], b.spikes[LB_CURIOUS], b.spikes[LB_CLINGY],
         b.spikes[LB_EXCITED], b.spikes[LB_SLEEPY], b.spikes[LB_FLINCH]);
  (void)seed;
  (void)i;
  return h1;
}

/* hand present 3 s, then gone for 60 s: does the clock reach the face? */
static void clingy_test(void) {
  LokiBrain b; int t;
  lb_reset(&b, LB_LEARN_SPIKE);
  rs = 991u;
  for (t = 0; t < 3000; t++) {               /* 60 s */
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    int petting = (t < 150);                 /* 3 s of hand */
    if (petting && (t % 5) == 0) { in[LB_IN_PET] = 1.0f; in[LB_IN_NEAR] = 1.0f; }
    if (!petting) b.quietMs += LB_DT_MS;
    lb_step(&b, in);
    if ((t % 250) == 249)
      printf("  t=%2ds quiet=%2ds face=%d  act H%.2f C%.2f L%.2f X%.2f S%.2f\n",
             (t + 1) / 50, b.quietMs / 1000, b.face,
             b.act[0], b.act[1], b.act[2], b.act[3], b.act[4]);
  }
}

/* three loud spikes, 2 s apart: excited on the rise, flinch too, then settle */
static void loud_test(void) {
  LokiBrain b; int t;
  lb_reset(&b, LB_LEARN_SPIKE);
  rs = 777u;
  for (t = 0; t < 400; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* a shout is ~0.3 s of level, not one 20 ms tick */
    if ((t >= 50 && t < 65) || (t >= 150 && t < 165) || (t >= 250 && t < 265))
      in[LB_IN_LOUD] = 1.0f;
    lb_step(&b, in);
    if ((t % 50) == 49)
      printf("  t=%4.1fs face=%d  act H%.2f X%.2f F%.2f S%.2f  wX %.2f  wF %.2f\n",
             (t + 1) * 0.02, b.face, b.act[0], b.act[3], b.act[5], b.act[4],
             b.w[LB_EXCITED][LB_IN_LOUD], b.w[LB_FLINCH][LB_IN_LOUD]);
  }
}

int main(void) {
  unsigned seeds[6] = { 1, 7, 13, 42, 99, 1234 };
  int mode, s;

  printf("pet only, 8 Hz, 10 s, six seeds\n");
  for (mode = 0; mode <= 2; mode++) {
    const char *name = mode == 0 ? "learning off" :
                       mode == 1 ? "per-step depression (bug)" :
                                   "per-spike gating (fix)";
    printf("\n== %s ==\n", name);
    for (s = 0; s < 6; s++) run(mode, seeds[s]);
  }
  printf("\n== clingy: 3 s of hand, then 60 s empty ==\n");
  clingy_test();
  printf("\n== loud: three spikes, no petting ==\n");
  loud_test();
  return 0;
}
