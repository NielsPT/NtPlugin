#pragma once

/**
 * @file PeakSensor.h
 * @author Niels Thøgersen (niels.thoegersen@gmail.com)
 * @brief Peak sensor component for audio processing.
 * Detect and tracks the peak amplitude of an audio signal. The peak
 *
 * @copyright Copyright (c) 2026
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU Affero General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option) any
 * later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "lib/Audio.h"
#include "lib/gcem.h"
#include <array>
#include <cstddef>

namespace NtFx {

/**
 * @brief Static method to apply the peak sensor algorithm.
 *
 * This method implements the core peak sensor algorithm, which detects the
 * peak amplitude of the input signal and applies an exponential decay to
 * smooth the detected peaks.
 *
 * @param alpha The smoothing factor for the peak detection.
 * @param p_state Reference to the internal state of the peak sensor.
 * @param x The input signal sample.
 * @return The detected peak amplitude.
 */
template <class audio_t>
static inline audio_t _peakSensor(signal_t alpha, audio_t& p_state, audio_t x) {
  auto xAbs = gcem::abs(x);
  auto sensRelease = alpha * p_state + (1 - alpha) * xAbs;
  auto ySens = gcem::max(xAbs, sensRelease);
  p_state = ySens;
  return ySens;
}

/**
 * @brief Peak sensor component for audio processing.
 *
 * The PeakSensor component detects and tracks the peak amplitude of an audio
 * signal. It uses an exponential decay to smooth the detected peaks, allowing
 * for a configurable release time. This component is useful in audio effects
 * that require peak detection, such as compressors, limiters, and more.
 *
 * @tparam signal_t The type of the audio signal (e.g., float, double).
 */
template <class audio_t = stereo_t>
struct PeakSensor;

template <>
struct PeakSensor<signal_t> {
  signal_t tRel_ms { 0 }; ///< Time constant for peak detection in milliseconds.
  signal_t _fs { 1 };
  signal_t _alpha { 0 }; ///< Smoothing factor for the peak detection.
  signal_t _state { 0 }; ///< Internal state of the peak sensor.

  /**
   * @brief Processes the input signal to detect and track the peak amplitude.
   *
   * This method applies the peak sensor algorithm to the input signal, updating
   * the internal state and returning the detected peak amplitude.
   *
   * @param x The input signal sample.
   * @return The detected peak amplitude.
   */
  signal_t process(signal_t x) noexcept {
    return _peakSensor<signal_t>(this->_alpha, this->_state, x);
  }

  /**
   * @brief Updates the internal parameters of the peak sensor.
   *
   * This method recalculates the smoothing factor (alpha) based on the current
   * time constant (tPeak_ms) and sample rate (fs).
   */
  void update() noexcept {
    this->_alpha = gcem::exp(signal_t(-2200.0) / (this->tRel_ms * this->_fs));
  }

  void reset(signal_t fs) noexcept {
    this->_fs = fs;
    this->_alpha = 0;
    this->_state = 0;
  }
};

template <>
struct PeakSensor<stereo_t> {
  PeakSensor<signal_t> l;
  PeakSensor<signal_t> r;
  signal_t tRel_ms { 0 };
  stereo_t process(stereo_t x) {
    return { this->l.process(x.l), this->r.process(x.r) };
  }
  void reset(signal_t fs) {
    this->l.reset(fs);
    this->r.reset(fs);
  }
  void update() noexcept {
    this->l.tRel_ms = this->tRel_ms;
    this->r.tRel_ms = this->tRel_ms;
    this->l.update();
    this->r.update();
  }
};

constexpr int defaultPeakSensorDelayLineLength = 192 * 10 * 8;

template <int delayLineLength = defaultPeakSensorDelayLineLength,
    class audio_t = stereo_t>
struct PeakHoldSensor;

/**
 * @brief Peak sensor with hold. Output will remain at the max value for
 * tHold_ms miliseconds when after peak and the curve will be delayed by the
 * same amount time when going down.
 *
 * @tparam signal_t Audio signal type.
 * @tparam delayLineLength Maximum delay time.
 */
template <int delayLineLength>
struct PeakHoldSensor<delayLineLength, signal_t> {
  std::array<signal_t, delayLineLength> _dl;
  signal_t _state { 0 }; ///< Internal state of the peak sensor.
  signal_t _xMax { 0 };
  signal_t tRel_ms { 0 }; ///< Time constant for peak detection in milliseconds.
  signal_t _fs { 1 };
  signal_t _alpha { 0 }; ///< Smoothing factor for the peak detection.
  signal_t tHold_ms { 0 };
  int _idx { 0 };
  int _nHold { 0 };
  int _holdCnt { 0 };

  /**
   * @brief Processes signal with peak sensor with hold.
   *
   * @param x Input.
   * @return signal_t Sensor output.
   */
  signal_t process(signal_t x) noexcept {
    auto _x = _peakSensor<signal_t>(this->_alpha, this->_state, x);
    this->_dl[this->_idx++] = _x;
    if (this->_idx >= delayLineLength) { this->_idx = 0; }
    if (_x >= this->_xMax) {
      this->_holdCnt = 0;
      this->_xMax = _x;
    } else if (this->_holdCnt < this->_nHold) {
      this->_holdCnt++;
    } else {
      auto readIdx = this->_idx - _nHold - 1;
      if (readIdx < 0) { readIdx += delayLineLength; }
      this->_xMax = this->_dl[size_t(readIdx)];
    }
    return this->_xMax;
  }

  /**
   * @brief Calculates coefficients.
   *
   */
  void update() noexcept {
    this->_nHold = int(this->tHold_ms * this->_fs / signal_t(1000.0));
    this->_nHold =
        (this->_nHold >= delayLineLength ? delayLineLength - 1 : this->_nHold);
    this->_alpha = gcem::exp(signal_t(-2200.0) / (this->tRel_ms * this->_fs));
  }

  void reset(signal_t fs) noexcept {
    this->_fs = fs;
    this->_alpha = 0;
    this->_state = 0;
  }
};

template <int delayLineLength>
struct PeakHoldSensor<delayLineLength, stereo_t> {
  PeakHoldSensor<delayLineLength, signal_t> l;
  PeakHoldSensor<delayLineLength, signal_t> r;
  signal_t tRel_ms { 0 };
  signal_t tHold_ms { 0 };
  stereo_t process(stereo_t x) {
    return { this->l.process(x.l), this->r.process(x.r) };
  }
  void reset(signal_t fs) {
    this->l.reset(fs);
    this->r.reset(fs);
  }
  void update() noexcept {
    this->l.tRel_ms = this->tRel_ms;
    this->r.tRel_ms = this->tRel_ms;
    this->l.tHold_ms = this->tHold_ms;
    this->r.tHold_ms = this->tHold_ms;
    this->l.update();
    this->r.update();
  }
};
}
