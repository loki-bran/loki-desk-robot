/* loki_brain.h - portable spiking mood core for the desk robot.
   Plain C99. Compiles as C (host harness) and as C++ (.ino include).
   One rule this file exists to get right:
     depression fires per SPIKE, never per STEP.
*/
#ifndef LOKI_BRAIN_H
#define LOKI_BRAIN_H

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LB_DT_MS 20
#define LB_N_IN 3
#define LB_N_NEU 6
#define LB_N_MOODS 5

enum { LB_IN_PET = 0, LB_IN_NEAR = 1, LB_IN_LOUD = 2 };
enum { LB_HAPPY = 0, LB_CURIOUS = 1, LB_CLINGY = 2,
       LB_EXCITED = 3, LB_SLEEPY = 4, LB_FLINCH = 5 };

/* learning rates: timing rule is symmetric; the 1.5x lives on the flinch pair */
#define LB_A_PLUS   0.010f
#define LB_A_MINUS  0.010f
#define LB_A_FLINCH 0.015f

#define LB_TRACE_DECAY 0.60f
#define LB_TRACE_TH    0.25f
#define LB_V_DECAY     0.90f
#define LB_THRESH      1.00f
#define LB_W_MAX       1.50f
#define LB_REFRAC_MS   40.0f
#define LB_FACE_HOLD_MS 3000
#define LB_INHIB        0.060f  /* winner suppresses the rest, per peer unit */
#define LB_IDLE_ACT     0.05f   /* below this the brain is not showing anything */

/* mode */
enum { LB_LEARN_OFF = 0, LB_LEARN_BUG = 1, LB_LEARN_SPIKE = 2 };

typedef struct {
  float v[LB_N_NEU];
  float act[LB_N_NEU];          /* readout EMA, this is what the face shows */
  float w[LB_N_NEU][LB_N_IN];
  float preTrace[LB_N_IN];
  float postTrace[LB_N_NEU];
  float refrac[LB_N_NEU];
  int   spikes[LB_N_NEU];
  int   moodSpikes;
  int   happySpikes;
  int   quietMs;                /* ms since NEAR last true */
  int   face;                   /* held face */
  int   holdMs;
  int   learn;                  /* LB_LEARN_* */
} LokiBrain;

static void lb_seed_weights(LokiBrain *b) {
  int n, i;
  for (n = 0; n < LB_N_NEU; n++)
    for (i = 0; i < LB_N_IN; i++) b->w[n][i] = 0.05f;
  b->w[LB_HAPPY][LB_IN_PET]    = 0.55f;
  b->w[LB_CURIOUS][LB_IN_NEAR] = 0.30f;
  b->w[LB_CLINGY][LB_IN_NEAR]  = 0.35f;
  b->w[LB_EXCITED][LB_IN_LOUD] = 0.40f;
  b->w[LB_FLINCH][LB_IN_LOUD]  = 0.45f;
  b->w[LB_SLEEPY][LB_IN_PET]   = 0.02f;
}

static float lb_total_act(const LokiBrain *b) {
  float s = 0.0f; int n;
  for (n = 0; n < LB_N_MOODS; n++) s += b->act[n];
  return s;
}

static void lb_reset(LokiBrain *b, int learnMode) {
  memset(b, 0, sizeof(*b));
  lb_seed_weights(b);
  b->face = LB_SLEEPY;
  b->learn = learnMode;
}

static void lb_weight(LokiBrain *b, int n, int i, float dw) {
  b->w[n][i] += dw;
  if (b->w[n][i] < 0.0f) b->w[n][i] = 0.0f;
  if (b->w[n][i] > LB_W_MAX) b->w[n][i] = LB_W_MAX;
}

static void lb_step(LokiBrain *b, const float in[LB_N_IN]) {
  int n, i;

  /* traces decay every step */
  for (i = 0; i < LB_N_IN; i++) b->preTrace[i] *= LB_TRACE_DECAY;
  for (n = 0; n < LB_N_NEU; n++) b->postTrace[n] *= LB_TRACE_DECAY;

  /* --- THE BUG, kept switchable so the harness can show it fail ---
     atech.dev's line (quoted behaviour): the depression branch runs every
     step while postTrace is above a very low threshold, for every synapse,
     whether or not anything spiked. 19 depress per 1 potentiate. */
  if (b->learn == LB_LEARN_BUG) {
    for (n = 0; n < LB_N_NEU; n++) {
      if (b->postTrace[n] > 0.01f)
        for (i = 0; i < LB_N_IN; i++)
          lb_weight(b, n, i, -LB_A_MINUS * b->postTrace[n]);
    }
  }

  /* presynaptic spikes: only here can a wrong-order pair depress */
  for (i = 0; i < LB_N_IN; i++) {
    if (in[i] > 0.5f) {
      b->preTrace[i] += 1.0f;
      if (b->learn == LB_LEARN_SPIKE) {
        for (n = 0; n < LB_N_NEU; n++) {
          if (b->postTrace[n] > LB_TRACE_TH) {   /* post BEFORE pre */
            float a = (n == LB_FLINCH) ? LB_A_FLINCH : LB_A_MINUS;
            lb_weight(b, n, i, -a * b->postTrace[n]);
          }
        }
      }
    }
  }

  /* integrate */
  {
  float peers = lb_total_act(b);
  for (n = 0; n < LB_N_NEU; n++) {
    float cur = 0.015f;                         /* nothing is dead */
    if (n < LB_N_MOODS) cur -= LB_INHIB * (peers - b->act[n]);
    for (i = 0; i < LB_N_IN; i++) cur += b->w[n][i] * in[i];

    if (n == LB_CLINGY) {                       /* a clock, not a spike */
      float q = (float)b->quietMs / 1000.0f;
      if (q > 45.0f) q = 45.0f;                 /* cap, or it reads needy */
      cur += 0.030f * q;                        /* crosses threshold ~25 s */
    }

    if (b->refrac[n] > 0.0f) { b->refrac[n] -= LB_DT_MS; }
    b->v[n] = b->v[n] * LB_V_DECAY + cur;
    b->act[n] = b->act[n] * 0.97f;

    if (b->refrac[n] <= 0.0f && b->v[n] >= LB_THRESH) {
      b->v[n] = 0.0f;
      b->refrac[n] = LB_REFRAC_MS;
      b->spikes[n]++;
      b->postTrace[n] += 1.0f;
      b->act[n] += 1.0f;
      if (n != LB_FLINCH) {
        b->moodSpikes++;
        if (n == LB_HAPPY) b->happySpikes++;
      }
      if (b->learn == LB_LEARN_SPIKE) {
        for (i = 0; i < LB_N_IN; i++) {
          if (b->preTrace[i] > LB_TRACE_TH) {   /* pre BEFORE post */
            float a = (n == LB_FLINCH) ? LB_A_FLINCH : LB_A_PLUS;
            lb_weight(b, n, i, a * b->preTrace[i]);
          }
        }
      }
    }
  }

  }

  /* face = loudest mood neuron, with a hold so it does not strobe.
     If nothing is firing the face is idle, not "whatever index 0 is". */
  {
    int best = 0;
    for (n = 1; n < LB_N_MOODS; n++)
      if (b->act[n] > b->act[best]) best = n;
    if (lb_total_act(b) < LB_IDLE_ACT) best = LB_SLEEPY;
    if (best != b->face) {
      b->holdMs += LB_DT_MS;
      if (b->holdMs >= LB_FACE_HOLD_MS) { b->face = best; b->holdMs = 0; }
    } else {
      b->holdMs = 0;
    }
  }
}

#ifdef __cplusplus
}
#endif
#endif
