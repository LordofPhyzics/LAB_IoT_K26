#ifndef __EMA_FILTER_H__
#define __EMA_FILTER_H__

#include <Arduino.h>

/**
 * Simple 1D Exponential Moving Average (EMA) low-pass filter.
 * Formula: y(k) = alpha * x(k) + (1 - alpha) * y(k - 1)
 */
struct EMAFilter {
  float alpha;      // Smoothing factor in (0, 1]
  float value;      // Current filtered estimate
  bool initialized; // Anchors first valid sample without ramping up from 0.0

  EMAFilter(float smoothing_alpha)
      : alpha(smoothing_alpha),
        value(0.0f),
        initialized(false) {}

  void reset() {
    value = 0.0f;
    initialized = false;
  }

  float update(float raw) {
    if (!initialized) {
      value = raw;
      initialized = true;
      return value;
    }

    value = alpha * raw + (1.0f - alpha) * value;
    return value;
  }
};

#endif // __EMA_FILTER_H__
