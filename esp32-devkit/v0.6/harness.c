/* harness.c - host proof for loki_brain.h
   Four measurements, fixed seeds, no hardware:

   1. scritch only, 8 Hz, 10 s at 50 Hz, six seeds, habituation off:
      all-happy total, happy share in the last 2 s, and per-neuron spikes.
   2. the same six seeds with habituation on, so the drop is a pair of rows
      rather than a claim.
   3. clingy: 3 s of hand, then 180 s empty, habituation off and on, printing
      when the face leaves clingy and how many clingy spikes the absence made.
   4. loud: three shouts with no scritching, to show LOUD does not habituate.

   Build:  gcc -O2 harness.c -o harness
*/
#include <stdio.h>
#include <stdlib.h>
#include "loki_brain.h"

static unsigned rs;
static unsigned xr(void){ rs ^= rs<<13; rs ^= rs>>17; rs ^= rs<<5; return rs; }
static float fr(void){ return (xr() & 0xffffff) / 16777216.0f; }

static int run(int mode, int hab, unsigned seed) {
  LokiBrain b;
  const int steps = 500;            /* 10 s at 50 Hz */
  int t, i, nextScritch = 0, switches = 0, prevFace;
  int hAll = 0, mAll = 0, h1 = 0, m1 = 0;

  lb_reset(&b, mode);
  lb_hab(&b, hab);
  prevFace = b.face;
  rs = seed ? seed*2654435761u : 2463534242u;
  for (i = 0; i < 6*LB_N_IN; i++) ((float*)&b.w)[i] += (fr()-0.5f)*0.06f;

  for (t = 0; t < steps; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* one hand near, scritching steadily at about 8 Hz */
    if (t >= nextScritch) {
      in[LB_IN_SCRITCH] = 1.0f; in[LB_IN_NEAR] = 1.0f;
      nextScritch = t + 4 + (int)(fr()*5.0f);   /* 6.5-10 Hz, jittered per seed */
    }
    b.quietMs = 0;                  /* the hand is here */

    {
      int beforeM = b.moodSpikes, beforeH = b.happySpikes;
      lb_step(&b, in);
      if (b.face != prevFace) { switches++; prevFace = b.face; }
      hAll += b.happySpikes - beforeH; mAll += b.moodSpikes - beforeM;
      if (t >= 400) { h1 += b.happySpikes - beforeH; m1 += b.moodSpikes - beforeM; }
    }
  }

  printf("seed %2u  mode %d  hab %d  happy %3d/%-3d last2s %2d/%-2d  h[scritch] %.2f  face %d  sw %2d  H%d C%d L%d X%d S%d F%d\n",
         seed, mode, hab, hAll, mAll, h1, m1, b.h[LB_IN_SCRITCH], b.face, switches,
         b.spikes[LB_HAPPY], b.spikes[LB_CURIOUS], b.spikes[LB_CLINGY],
         b.spikes[LB_EXCITED], b.spikes[LB_SLEEPY], b.spikes[LB_FLINCH]);
  (void)seed;
  return hAll;
}

/* hand present 3 s, then empty. Does the clock reach the face, and does it
   let go? Prints every 20 s, then the summary the claim rests on. */
static void clingy_test(int hab) {
  LokiBrain b; int t, entered = -1, left = -1, wasClingy = 0;
  int c0 = 0;
  lb_reset(&b, LB_LEARN_SPIKE);
  lb_hab(&b, hab);
  rs = 991u;
  c0 = b.spikes[LB_CLINGY];
  for (t = 0; t < 9000; t++) {               /* 180 s */
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    int here = (t < 150);                    /* 3 s of hand */
    if (here && (t % 5) == 0) { in[LB_IN_SCRITCH] = 1.0f; in[LB_IN_NEAR] = 1.0f; b.quietMs = 0; }
    else if (!here) b.quietMs += LB_DT_MS;
    lb_step(&b, in);

    if (b.face == LB_CLINGY) {
      if (!wasClingy) { wasClingy = 1; if (entered < 0) entered = (t + 1) / 50; }
    } else if (wasClingy) {
      wasClingy = 0; if (left < 0 && entered >= 0) left = (t + 1) / 50;
    }
    if ((t % 1000) == 999)
      printf("  t=%3ds quiet=%3ds face=%d  act H%.2f C%.2f L%.2f X%.2f S%.2f\n",
             (t + 1) / 50, b.quietMs / 1000, b.face,
             b.act[0], b.act[1], b.act[2], b.act[3], b.act[4]);
  }
  printf("  summary: clingy from %ds to %ds, %d clingy spikes, h[near] %.2f, final face %d\n",
         entered, left, b.spikes[LB_CLINGY] - c0, b.h[LB_IN_NEAR], b.face);
}

/* three loud spikes, 2 s apart: excited on the rise, flinch too, then settle.
   Run with habituation on: if LOUD habituated, the third shout would be weaker
   than the first. It is not, by design. */
static void loud_test(void) {
  LokiBrain b; int t;
  lb_reset(&b, LB_LEARN_SPIKE);
  lb_hab(&b, LB_HAB_ON);
  rs = 777u;
  for (t = 0; t < 400; t++) {
    float in[LB_N_IN] = { 0.0f, 0.0f, 0.0f };
    /* a shout is ~0.3 s of level, not one 20 ms tick */
    if ((t >= 50 && t < 65) || (t >= 150 && t < 165) || (t >= 250 && t < 265))
      in[LB_IN_LOUD] = 1.0f;
    lb_step(&b, in);
    if ((t % 50) == 49)
      printf("  t=%4.1fs face=%d  act H%.2f X%.2f F%.2f S%.2f  wX %.2f  wF %.2f  h[loud] %.2f\n",
             (t + 1) * 0.02, b.face, b.act[0], b.act[3], b.act[5], b.act[4],
             b.w[LB_EXCITED][LB_IN_LOUD], b.w[LB_FLINCH][LB_IN_LOUD], b.h[LB_IN_LOUD]);
  }
}

int main(void) {
  unsigned seeds[6] = { 1, 7, 13, 42, 99, 1234 };
  int mode, s;

  printf("scritch only, 8 Hz, 10 s, six seeds, habituation off\n");
  for (mode = 0; mode <= 2; mode++) {
    const char *name = mode == 0 ? "learning off" :
                       mode == 1 ? "per-step depression (bug)" :
                                   "per-spike gating (fix)";
    printf("\n== %s ==\n", name);
    for (s = 0; s < 6; s++) run(mode, LB_HAB_OFF, seeds[s]);
  }

  printf("\n== per-spike gating (fix), habituation on ==\n");
  for (s = 0; s < 6; s++) run(LB_LEARN_SPIKE, LB_HAB_ON, seeds[s]);

  printf("\n== clingy: 3 s of hand, then 180 s empty, habituation off ==\n");
  clingy_test(LB_HAB_OFF);
  printf("\n== clingy: same, habituation on ==\n");
  clingy_test(LB_HAB_ON);

  printf("\n== loud: three shouts, no scritching, habituation on ==\n");
  loud_test();
  return 0;
}
