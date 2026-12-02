/*
 * Copyright (C) 2026 Niels Thøgersen, NTlyd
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
 **/

#pragma once

#include "lib/Audio.h"
#include "lib/Component.h"
#include "lib/FirstOrder.h"
#include "lib/SoftClip.h"

namespace NtFx {

struct Transformer final : public ComponentBase<Audio> {
  NtFx::Clip::Soft5 clip;
  NtFx::FirstOrder::Filter<NtFx::FirstOrder::Shape::lpf> preemphLpf;
  NtFx::FirstOrder::Filter<NtFx::FirstOrder::Shape::hpf> deemphHpf;
  signal_t fc_hz       = 250;
  signal_t lfCutoff_hz = 20;
  signal_t _preemphGain_lin { 0 };
  Audio process(Audio x) noexcept override {
    auto yShelf = x + this->preemphLpf.process(x) * this->_preemphGain_lin;
    auto yClip  = clip.process(yShelf);
    auto yHpf   = this->deemphHpf.process(yClip);
    return yHpf;
  }
  void update() noexcept override {
    if (this->fc_hz < 20) { this->fc_hz = 20; }
    this->_preemphGain_lin = this->fc_hz / this->lfCutoff_hz - 1;
    this->deemphHpf.fc_hz  = fc_hz;
    this->preemphLpf.update();
    this->deemphHpf.update();
    this->clip.update();
  }
  void reset(signal_t fs) noexcept override {
    this->_fs              = fs;
    this->preemphLpf.fc_hz = this->lfCutoff_hz;
    this->preemphLpf.reset(fs);
    this->deemphHpf.reset(fs);
    this->clip.reset(fs);
    this->update();
  }
};
}