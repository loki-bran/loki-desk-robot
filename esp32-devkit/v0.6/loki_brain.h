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

enum { LB_IN_SCRITCH = 0, LB_IN_NEAR = 1, LB_IN_LOUD = 2 };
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
enum { LB_HAB_OFF = 0, LB_HAB_ON = 1 };

/* habituation: one leaky value per input channel, added to on every stimulus
   and decaying on its own clock. The shape is mille-okws/pestinha's
   per-channel table (d and tau_rec per channel); the rates below were picked
   on the harness, not copied from it.
   LOUD is exempt on purpose: a shout must not fade, or the robot stops
   flinching at the one thing it should never get used to. */
#define LB_HAB_D_SCRITCH   0.0050f
#define LB_HAB_D_NEAR      0.0030f
#define LB_HAB_D_LOUD      0.0000f
#define LB_HAB_TAU_SCRITCH 120.0f   /* seconds back to calm */
#define LB_HAB_TAU_NEAR     60.0f
#define LB_HAB_TAU_LOUD      1.0f
#define LB_HAB_MAX          0.90f   /* never fully deaf */

/* clingy: absence rises to a peak, then lets go. A clock with no ceiling is a
   ratchet, and a robot alone for an hour should not sit at maximum need. */
#define LB_CLINGY_GAIN    0.030f
#define LB_CLINGY_PEAK_S  25.0f
#define LB_CLINGY_TAU_S   30.0f

typedef struct {
  float v[LB_N_NEU];
  float act[LB_N_NEU];          /* readout EMA, this is what the face shows */
  float w[LB_N_NEU][LB_N_IN];
  float h[LB_N_IN];             /* habituation, 0 = fully responsive */
  float clingyDrive;            /* leaks after the peak, see lb_step */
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
  int   hab;                    /* LB_HAB_* */
} LokiBrain;

static void lb_seed_weights(LokiBrain *b) {
  int n, i;
  for (n = 0; n < LB_N_NEU; n++)
    for (i = 0; i < LB_N_IN; i++) b->w[n][i] = 0.05f;
  b->w[LB_HAPPY][LB_IN_SCRITCH] = 0.55f;
  b->w[LB_CURIOUS][LB_IN_NEAR] = 0.30f;
  b->w[LB_CLINGY][LB_IN_NEAR]  = 0.35f;
  b->w[LB_EXCITED][LB_IN_LOUD] = 0.40f;
  b->w[LB_FLINCH][LB_IN_LOUD]  = 0.45f;
  b->w[LB_SLEEPY][LB_IN_SCRITCH] = 0.02f;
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

static const float LB_HAB_D[LB_N_IN]   = { LB_HAB_D_SCRITCH, LB_HAB_D_NEAR, LB_HAB_D_LOUD };
static const float LB_HAB_TAU[LB_N_IN] = { LB_HAB_TAU_SCRITCH, LB_HAB_TAU_NEAR, LB_HAB_TAU_LOUD };

static void lb_hab(LokiBrain *b, int on) { b->hab = on; }

static void lb_step(LokiBrain *b, const float in[LB_N_IN]) {
  int n, i;
  float ineff[LB_N_IN];

  /* habituation decays on its own clock, every step, whether or not anything
     is happening */
  if (b->hab) {
    for (i = 0; i < LB_N_IN; i++) {
      float dt_s = LB_DT_MS / 1000.0f;
      b->h[i] *= (1.0f - dt_s / LB_HAB_TAU[i]);   /* 0.02/120: linear == exp */
      if (b->h[i] > LB_HAB_MAX) b->h[i] = LB_HAB_MAX;
    }
  }

  /* what the neurons actually see: a habituated channel is quieter, not gone */
  for (i = 0; i < LB_N_IN; i++)
    ineff[i] = in[i] * (1.0f - (b->hab ? b->h[i] : 0.0f));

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
    if (in[i] > 0.5f) {                     /* the stimulus arrived... */
      if (b->hab && LB_HAB_D[i] > 0.0f) {   /* ...and it counts, tired or not */
        b->h[i] += LB_HAB_D[i];
        if (b->h[i] > LB_HAB_MAX) b->h[i] = LB_HAB_MAX;
      }
    }
    if (ineff[i] > 0.5f) {                  /* ...this is what the neuron hears */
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
    for (i = 0; i < LB_N_IN; i++) cur += b->w[n][i] * ineff[i];

    if (n == LB_CLINGY) {                       /* a clock, not a spike */
      float q = (float)b->quietMs / 1000.0f;
      if (q <= LB_CLINGY_PEAK_S) {
        b->clingyDrive = LB_CLINGY_GAIN * q;    /* rises: the hand is missed */
      } else {
        /* then leaks away instead of ratcheting */
        b->clingyDrive *= (1.0f - (LB_DT_MS / 1000.0f) / LB_CLINGY_TAU_S);
      }
      /* absence is damped by how used to company the robot is */
      cur += b->clingyDrive * (1.0f - (b->hab ? b->h[LB_IN_NEAR] : 0.0f));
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
