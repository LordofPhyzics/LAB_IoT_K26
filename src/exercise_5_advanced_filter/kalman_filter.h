#ifndef __KALMAN_FILTER_H__
#define __KALMAN_FILTER_H__

#include <Arduino.h>

/**
 * Lightweight 1D Kalman Filter for slow-varying scalar sensor signals.
 * Process model: x(k) = x(k-1) + w,  w ~ N(0, Q)
 * Measurement:   z(k) = x(k)   + v,  v ~ N(0, R)
 */
struct KalmanFilter1D {
  float q;          // Process noise variance
  float r;          // Measurement noise variance
  float p_init;     // Initial estimate error covariance
  float x;          // Filtered state estimate
  float p;          // Current estimate error covariance
  float k;          // Latest Kalman gain
  bool initialized; // Anchors first valid sample without lag from 0.0

  KalmanFilter1D(float process_noise, float meas_noise, float initial_cov = 1.0f)
      : q(process_noise),
        r(meas_noise),
        p_init(initial_cov),
        x(0.0f),
        p(initial_cov),
        k(0.0f),
        initialized(false) {}

  void reset() {
    x = 0.0f;
    p = p_init;
    k = 0.0f;
    initialized = false;
  }

  float update(float z) {
    if (!initialized) {
      x = z;
      p = p_init;
      k = 1.0f;
      initialized = true;
      return x;
    }

    // Predict
    p += q;

    // Update
    k = p / (p + r);
    x += k * (z - x);
    p *= (1.0f - k);
    return x;
  }
};

/**
 * Returns the median of 3 values to suppress isolated impulse outliers
 * before feeding the signal into the linear Kalman stage.
 */
inline float median3(float a, float b, float c) {
  if ((a <= b && b <= c) || (c <= b && b <= a)) {
    return b;
  }
  if ((b <= a && a <= c) || (c <= a && a <= b)) {
    return a;
  }
  return c;
}

#endif // __KALMAN_FILTER_H__
