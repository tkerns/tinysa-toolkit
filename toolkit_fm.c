/*
 * tinySA Toolkit: calculation of FM deviation from zero span sweeps (experimental, test tones only).
 * Copyright (c) 2026 Tom Kerns
 *
 * This is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 *
 * The software is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

// NOT PART OF THE FIRMWARE YET: nothing includes this file. tools/fm-test compiles it with the
// firmware's compiler and runs it on the archived bench traces. Design: docs/fm-deviation-plan.md.
//
// The receiver is tuned 30 kHz beside the carrier, on the slope of the 30 kHz filter: when the carrier
// moves, the level moves. A calibration sweep over the unmodulated carrier gives the shape of the slope,
// and with it each level reading is converted back into the frequency of the carrier.
// Everything is measured on both sides of the carrier. A level change moves both sides the same way, a
// frequency change moves them in opposite ways, so the two can be told apart.
//
// LIMITATION: that is only true if the level stays the same while the sweeps are taken. 2 dB of change
// between the two sides reads as 1.1 kHz of carrier offset, with status FM_OK. Nothing here notices it.
// Before a page uses this: alternate the sides and compare the sweeps of one side (see the plan).
//
// Units: frequencies in Hz; levels in 1/256 dB, so a level fits in an int16_t (-128 to +128 dB) and
// rounding costs almost nothing (the receiver itself has steps of 0.5 dB).
//
// Memory: fm_cal_t 88 bytes, fm_side_t 142 bytes for each side, no copies of the sweeps.

#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#define FM_DB         256                 // level units in 1 dB
#define FM_TUNE       30000               // the receiver is tuned this far beside the carrier
#define FM_FIRST      20000               // the slope is known from here ...
#define FM_STEP       1000                // ... in steps of this ...
#define FM_NODES      21                  // ... up to 40 kHz
#define FM_AVERAGE    1500                // a point of the slope is the average over +/- this
#define FM_BINS       64                  // 0.5 dB each: 32 dB, twice what the slope covers
#define FM_SWEEPS     4                   // sweeps on each side for one result

// Starting values, to be tested on the bench (docs/fm-deviation-plan.md)
#define FM_MAX_LEVEL  (3 * FM_DB)         // level change since the calibration
#define FM_MAX_OFFSET 2000                // carrier moved since the calibration
// A steady carrier can flicker between two level steps of 0.5 dB. That is 0.54 kHz here and gives up to
// 0.38 kHz in v->rms without any FM, so smaller values and differences mean nothing.
#define FM_MAX_FLOOR  400                 // Hz: more than this after a calibration means FM was on
#define FM_MIN_DIFFER 400                 // Hz: a smaller difference is not reported

enum { FM_ABOVE, FM_BELOW };              // tuned above or below the carrier

typedef enum {
  FM_OK,
  FM_NO_CALIBRATION,                      // no carrier in the middle, or the slope has the wrong shape
  FM_NO_DATA,                             // not enough sweeps
  FM_OUT_OF_RANGE,                        // a reading is not on the known part of the slope
  FM_LEVEL_CHANGED,
  FM_CARRIER_MOVED,
  FM_SIDES_DIFFER,                        // the two sides give another deviation: noise or a neighbour signal
  FM_NOT_A_TONE                           // the peaks do not belong to a sine: noise, or not a test tone
} fm_status_t;

typedef struct {
  int16_t slope[2][FM_NODES];             // level at 20, 21 .. 40 kHz above and below the carrier
  int32_t carrier;                        // where the carrier is, from the middle of the calibration sweep
} fm_cal_t;

// The readings of one side. Only how often each level came is kept, not when: that is all the calculation
// needs, and it can be repeated for another level correction without the sweeps.
typedef struct {
  uint16_t count[FM_BINS];
  int16_t  base;                          // the level of the middle bin
  uint8_t  low[FM_SWEEPS], high[FM_SWEEPS]; // lowest and highest bin of each sweep
  uint8_t  sweeps;
  bool     outside;                       // a reading did not fit in the bins
} fm_side_t;

typedef struct {
  int32_t peak;                           // half of highest minus lowest: the deviation
  int32_t up, down;                       // peaks above and below the average
  int32_t rms;                            // the deviation if it is a sine, from all readings
  int32_t offset;                         // average frequency, from the calibrated carrier
} fm_value_t;

// Rounds to the nearest whole number. A plain (int) cuts off toward zero.
static int fm_round(float x)
{
  return (int)(x < 0 ? x - 0.5f : x + 0.5f);
}

// Start of a new measurement: 0 sweeps. Call it for both sides.
static void fm_clear(fm_side_t *s)
{
  *s = (fm_side_t){ 0 };
}

// The distance of a point where the level falls through "limit", between readings i and i + dir
static float fm_crossing(const float *dbm, int points, int i, int dir, float limit)
{
  while (i + dir >= 0 && i + dir < points) {
    if (dbm[i + dir] <= limit)
      return i + dir * (dbm[i] - limit) / (dbm[i] - dbm[i + dir]);
    i += dir;
  }
  return -1;
}

// Learn the slopes from one sweep over the unmodulated carrier. The span is in Hz, 100 kHz is right.
// A modulated carrier is not always noticed here: always follow with fm_confirm().
static fm_status_t fm_calibrate(fm_cal_t *cal, const float *dbm, int points, int span)
{
  int top = 0;
  for (int i = 1; i < points; i++)
    if (dbm[i] > dbm[top])
      top = i;
  // The top is flat over several kHz, so the strongest reading is not the middle. The points 10 dB
  // down are on the steep part and give the middle well.
  float left  = fm_crossing(dbm, points, top, -1, dbm[top] - 10);
  float right = fm_crossing(dbm, points, top,  1, dbm[top] - 10);
  if (left < 0 || right < 0)
    return FM_NO_CALIBRATION;
  float step = (float)span / (points - 1);
  float middle = (left + right) / 2;
  cal->carrier = fm_round(middle * step - span / 2);

  for (int side = FM_ABOVE; side <= FM_BELOW; side++) {
    float dir = (side == FM_ABOVE ? 1 : -1) / step;       // readings per Hz, away from the carrier
    int16_t *slope = cal->slope[side];
    for (int k = 0; k < FM_NODES; k++) {
      int f = FM_FIRST + k * FM_STEP;
      float at = middle + dir * f, wide = FM_AVERAGE / step;
      if (at < wide || at + wide >= points - 1)
        return FM_NO_CALIBRATION;                         // the carrier is too far from the middle
      int from = (int)(at - wide) + 1, to = (int)(at + wide);
      float sum = 0;
      for (int i = from; i <= to; i++)
        sum += dbm[i];
      slope[k] = fm_round(sum * FM_DB / (to - from + 1));
      if (k && slope[k] >= slope[k - 1])
        return FM_NO_CALIBRATION;                         // must fall all the way
    }
    int fall = (slope[9] - slope[11]) / 2;                // dB per kHz at 30 kHz: 0.90 to 0.93 on the bench
    if (fall < FM_DB * 8 / 10 || fall > FM_DB)
      return FM_NO_CALIBRATION;
  }
  return FM_OK;
}

// Add one zero span sweep on this side
static void fm_add_sweep(fm_side_t *s, const float *dbm, int points)
{
  if (s->sweeps >= FM_SWEEPS || points < 2)
    return;
  if (s->sweeps == 0)
    s->base = fm_round(dbm[0] * FM_DB);
  int low = FM_BINS, high = -1;
  // Without the last reading: upstream's fast zero span measures it later than the others (Si446x_RSSI())
  for (int i = 0; i < points - 1; i++) {
    int bin = FM_BINS / 2 + ((fm_round(dbm[i] * FM_DB) - s->base + FM_DB / 4) >> 7);   // >> 7: 0.5 dB
    if (bin < 0 || bin >= FM_BINS) {
      s->outside = true;
      continue;
    }
    s->count[bin]++;
    if (bin < low)  low = bin;
    if (bin > high) high = bin;
  }
  s->low[s->sweeps] = low;
  s->high[s->sweeps] = high;
  s->sweeps++;
}

// The frequency of the carrier, from the calibrated carrier, that gives the level of this bin.
// "change" is the level change since the calibration. False when it is not on the known slope.
static bool fm_frequency(const fm_cal_t *cal, int side, const fm_side_t *s, int bin, int change, float *f)
{
  const int16_t *slope = cal->slope[side];
  int level = s->base + (bin - FM_BINS / 2) * (FM_DB / 2) - change;
  if (level > slope[0] || level < slope[FM_NODES - 1])
    return false;
  int k = 0;
  while (k < FM_NODES - 2 && level < slope[k + 1])
    k++;
  float distance = FM_FIRST + FM_STEP * (k + (float)(slope[k] - level) / (slope[k] - slope[k + 1]));
  // Tuned above: a higher carrier comes nearer. Tuned below: it goes away.
  *f = side == FM_ABOVE ? FM_TUNE - distance : distance - FM_TUNE;
  return true;
}

// The middle one of a few values, or the average of the middle two
static float fm_median(float *v, int n)
{
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && v[j] < v[j - 1]; j--) {
      float t = v[j]; v[j] = v[j - 1]; v[j - 1] = t;
    }
  return (v[(n - 1) / 2] + v[n / 2]) / 2;
}

// All values of one side, for a known level change
static fm_status_t fm_one_side(const fm_cal_t *cal, int side, const fm_side_t *s, int change, fm_value_t *v)
{
  float f, sum = 0, squares = 0, high[FM_SWEEPS], low[FM_SWEEPS];
  int n = 0;
  if (s->sweeps == 0)
    return FM_NO_DATA;
  for (int bin = 0; bin < FM_BINS; bin++)
    if (s->count[bin]) {
      if (!fm_frequency(cal, side, s, bin, change, &f))
        return FM_OUT_OF_RANGE;
      f /= 1000;                                          // kHz: the squares stay small, a float has 7 digits
      sum += f * s->count[bin];
      squares += f * f * s->count[bin];
      n += s->count[bin];
    }
  float average = sum / n, spread = squares / n - average * average;
  average *= 1000;
  // The middle value of the sweeps: one disturbed sweep does not decide
  for (int i = 0; i < s->sweeps; i++) {
    fm_frequency(cal, side, s, side == FM_ABOVE ? s->high[i] : s->low[i], change, &high[i]);
    fm_frequency(cal, side, s, side == FM_ABOVE ? s->low[i] : s->high[i], change, &low[i]);
  }
  v->offset = fm_round(average);
  v->up     = fm_round(fm_median(high, s->sweeps) - average);
  v->down   = fm_round(average - fm_median(low, s->sweeps));
  v->peak   = (v->up + v->down) / 2;
  v->rms    = spread > 0 ? fm_round(1000 * sqrtf(2 * spread)) : 0;   // the peak of a sine is its RMS value x 1.41
  return FM_OK;
}

static bool fm_differ(int32_t a, int32_t b)
{
  int32_t d = a > b ? a - b : b - a;
  return d > FM_MIN_DIFFER && d > (a + b) * 15 / 200;     // more than 15 % of their average
}

// The result of both sides. The values are filled in, with "change" in 1/256 dB, for every status after
// FM_OUT_OF_RANGE, so a page can show what is wrong; only FM_OK is a deviation to show.
static fm_status_t fm_result(const fm_cal_t *cal, const fm_side_t side[2], fm_value_t *v, int *change)
{
  if (side[FM_ABOVE].sweeps < FM_SWEEPS || side[FM_BELOW].sweeps < FM_SWEEPS)
    return FM_NO_DATA;
  if (side[FM_ABOVE].outside || side[FM_BELOW].outside)
    return FM_OUT_OF_RANGE;
  // Find the level change that puts the carrier at the same frequency for both sides. First guess: the
  // average level of both sides, against the level of the slope at 30 kHz. Then correct it by what the
  // sides still differ; the slope is almost straight, so a few rounds are enough.
  float sum = 0;
  for (int i = FM_ABOVE; i <= FM_BELOW; i++) {
    int32_t bins = 0, n = 0;
    for (int bin = 0; bin < FM_BINS; bin++) {
      bins += (bin - FM_BINS / 2) * side[i].count[bin];
      n += side[i].count[bin];
    }
    sum += side[i].base + (float)bins * (FM_DB / 2) / n - cal->slope[i][FM_NODES / 2];
  }
  int c = fm_round(sum / 2), correct = 0;
  fm_value_t a, b;
  for (int round = 0; round < 6; round++) {
    c += correct;
    if (fm_one_side(cal, FM_ABOVE, &side[FM_ABOVE], c, &a) != FM_OK ||
        fm_one_side(cal, FM_BELOW, &side[FM_BELOW], c, &b) != FM_OK)
      return FM_OUT_OF_RANGE;
    correct = (a.offset - b.offset) * (FM_DB * 9 / 10) / 2000;                   // about 0.9 dB per kHz
  }
  *change = c;
  v->peak   = (a.peak + b.peak) / 2;
  v->up     = (a.up + b.up) / 2;
  v->down   = (a.down + b.down) / 2;
  v->rms    = (a.rms + b.rms) / 2;
  v->offset = (a.offset + b.offset) / 2;
  if (c > FM_MAX_LEVEL || c < -FM_MAX_LEVEL)
    return FM_LEVEL_CHANGED;
  if (v->offset > FM_MAX_OFFSET || v->offset < -FM_MAX_OFFSET)
    return FM_CARRIER_MOVED;
  if (fm_differ(a.rms, b.rms))                            // not the peaks: they move by whole level steps
    return FM_SIDES_DIFFER;
  if (fm_differ(v->peak, v->rms))
    return FM_NOT_A_TONE;
  return FM_OK;
}

// The second half of a calibration: sweeps on both sides, still without modulation. They must show hardly
// any deviation, else the carrier was modulated. v->rms and v->peak are then the floor to show.
static fm_status_t fm_confirm(const fm_cal_t *cal, const fm_side_t side[2], fm_value_t *v, int *change)
{
  fm_status_t status = fm_result(cal, side, v, change);
  if (status == FM_NO_DATA)
    return status;
  return (status == FM_OK || status == FM_NOT_A_TONE) && v->rms <= FM_MAX_FLOOR ? FM_OK : FM_NO_CALIBRATION;
}
