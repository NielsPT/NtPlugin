#pragma once

/**
 * @file RmsSensor.h
 * @author Niels Thøgersen (niels.thoegersen@gmail.com)
 * @brief RMS sensor for audio. Accumulates in multiple stages, with a one
 * milliseond accumulator followed by a user controllable accumulator. This
 * means that the output has a real world sample rate of 1 kHz.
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
// #include "lib/Component.h"
#include "lib/gcem.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>

namespace NtFx {

template <double tRmsMax_ms = 40.0, class audio_t = stereo_t>
struct ShortRmsSensor {
  constexpr static const int nDlMax = int(tRmsMax_ms * 192.0 * 8.0);
  std::array<audio_t, nDlMax> _dl;
  audio_t _acc { 0 };
  signal_t _fs { 1 };
  signal_t t_ms { 0 };
  int _i { 0 };
  int _n { 1 };
  audio_t process(audio_t x) noexcept {
    this->processDelayLine(x);
    return this->getRms();
  }
  void processDelayLine(audio_t x) noexcept {
    auto x2 = x * x;
    this->_acc += x2 - this->_dl[size_t(this->_i)];
    if (this->_acc < 10e-12) { this->_acc = 0; }
    this->_dl[size_t(this->_i++)] = x2;
    if (this->_i >= this->_n) { this->_i = 0; }
  }
  audio_t getRms() const noexcept {
    auto tmp = gcem::sqrt(signal_t(2.0) * this->_acc / signal_t(this->_n));
    return tmp;
  }
  void update() noexcept {
    auto n = int(gcem::floor(this->t_ms * 0.001 * this->_fs));
    if (n == this->_n) { return; }
    this->_n = n;
    if (n == 0) { this->_n = 1; }
    this->_i   = 0;
    this->_acc = 0;
    std::fill(this->_dl.begin(), this->_dl.end(), 0);
  }
  void reset(signal_t fs) { this->_fs = fs; }
};

// template <double tRmsMax_ms>
// struct ShortRmsSensorStereo
//     : public StereoComponent<signal_t, ShortRmsSensorMono<tRmsMax_ms>> {
//   signal_t t_ms { 0 };
//   void update() noexcept {
//     this->l.tRms_ms = this->t_ms;
//     this->r.tRms_ms = this->t_ms;
//     this->l.update();
//     this->r.update();
//   }
//   stereo_t getRms() const noexcept {
//     return { this->l.getRms(), this->r.getRms() };
//   }
// };

// template <double t_ms = 40.0>
// using ShortRmsSensor = ShortRmsSensorStereo<t_ms>;
}