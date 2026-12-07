#pragma once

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
 *
 * You are free to download, build and use this code for commercial
 * purposes. Just don't resell it or a build of it, modified or otherwise.
 **/

#include "lib/Audio.h"
#include "lib/Biquad.h"
#include "lib/Comp.h"
#include "lib/Plugin.h"
#include "lib/utils.h"
#include <array>
#include <cstddef>

struct ntDynamicEq : public NtFx::Plugin {
  enum Bands { lf, loMid, hiMid, hf, n };
  enum AttRelMode { relative, user };
  static constexpr std::array<std::string, Bands::n> bandNames {
    "Low", "Low Mid", "High Mid", "High"
  };

  std::array<NtFx::Biquad::EqBand, Bands::n> bands;
  std::array<NtFx::Comp::PeakSideChainLin, Bands::n> scs;
  std::array<signal_t, Bands::n> gain_lin;
  std::array<bool, Bands::n> solos = { false, false, false, false };
  std::array<bool, Bands::n> mutes = { false, false, false, false };
  signal_t attScale { 0.25 };
  signal_t relScale { 4 };
  AttRelMode attRelMode { relative };
  bool bypassEnable { false };
  bool soloAny { false };

  ntDynamicEq() {
    for (size_t i = 0; i < Bands::n; i++) {
      this->layout.knobGroups.push_back({ .name = bandNames[i] });
    }
    for (size_t i = 0; i < Bands::n; i++) {
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val  = &this->bands[i].settings.gain_db,
          .name   = "Gain",
          .suffix = " dB",
          .minVal = -20,
          .maxVal = 20,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val    = &this->bands[i].settings.fc_hz,
          .name     = "Freq",
          .suffix   = " Hz",
          .minVal   = 20,
          .maxVal   = 20e3,
          .midPoint = 2e3,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val    = &this->bands[i].settings.q,
          .name     = "Q",
          .minVal   = 0.5,
          .maxVal   = 10,
          .midPoint = 1,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val  = &this->scs[i].settings.thresh_db,
          .name   = "Thresh",
          .suffix = " dB",
          .minVal = -60,
          .maxVal = 0,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val    = &this->scs[i].settings.ratio,
          .name     = "Ratio",
          .minVal   = 1,
          .maxVal   = 20,
          .midPoint = 2,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val    = &this->scs[i].settings.tAtt_ms,
          .name     = "Attack",
          .suffix   = " ms",
          .minVal   = 0.01,
          .maxVal   = 200.0,
          .midPoint = 5,
          .isActive = false,
      });
      this->layout.knobGroups[i].primaryKnobs.push_back({
          .p_val    = &this->scs[i].settings.tRel_ms,
          .name     = "Release",
          .suffix   = " ms",
          .minVal   = 0.1,
          .maxVal   = 800.0,
          .midPoint = 100.0,
          .isActive = false,
      });
    }
    this->layout.secondaryKnobs = {
      {
          .p_val    = &this->attScale,
          .name     = "Relative Att",
          .minVal   = 1.0 / 4.0,
          .maxVal   = 4.0,
          .midPoint = 1.0,
      },
      {
          .p_val    = &this->relScale,
          .name     = "Relative Rel",
          .minVal   = 1.0,
          .maxVal   = 16.0,
          .midPoint = 4.0,
      },
    };
    this->layout.toggleSets = {
      { "Solo", { } },
      { "Bypass", { } },
      { "Link", { } },
    };
    this->layout.radioButtons = {
      { (int*)&this->attRelMode, "Att/Rel", { "Relative", "Variable" } },
    };
    for (size_t i = 0; i < Bands::n; i++) {
      this->layout.toggleSets[0].toggles.push_back({
          .p_val = &this->solos[i],
          .name  = bandNames[i],
      });
      this->layout.toggleSets[1].toggles.push_back({
          .p_val = &this->mutes[i],
          .name  = bandNames[i],
      });
      this->layout.toggleSets[2].toggles.push_back({
          .p_val = &this->scs[i].settings.linkEnable,
          .name  = bandNames[i],
      });
    }
    this->layout.toggles = {
      { .p_val = &this->bypassEnable, .name = "Bypass" },
    };
    for (size_t i = 0; i < Bands::n; i++) {
      this->layout.meters.push_back({
          .name    = bandNames[i],
          .dbPrDot = 1,
          .invert  = true,
      });
    }
    this->layout.meters[this->layout.meters.size() - 1].hasScale = true;
    this->bands[Bands::lf].settings.fc_hz                        = 100;
    this->bands[Bands::loMid].settings.fc_hz                     = 500;
    this->bands[Bands::hiMid].settings.fc_hz                     = 2e3;
    this->bands[Bands::hf].settings.fc_hz                        = 10e3;
    this->layout.spec.defaultFontSize                            = 14;
    this->updateDefaults();
  }

  stereo_t process(stereo_t x) noexcept {
    this->updatePeakLevel(0, x);
    if (this->bypassEnable) {
      this->updatePeakLevel(1, x);
      return x;
    }
    stereo_t acc { 0, 0 };
    if (!this->soloAny) { acc = x; }
    std::array<stereo_t, Bands::n> gr { 1, 1, 1, 1 };
    for (size_t i = 0; i < Bands::n; i++) {
      auto yFlt = this->bands[i].process(x);
      gr[i]     = this->scs[i].process(yFlt);
      if (!this->soloAny) {
        if (this->mutes[i]) { continue; }
        acc += yFlt * (gr[i] * this->gain_lin[i] - 1);
      } else if (this->solos[i]) {
        if (this->mutes[i]) {
          acc += yFlt;
        } else {
          acc += yFlt * gr[i] * this->gain_lin[i];
        }
      }
    }
    this->updatePeakLevel(1, acc);
    this->updatePeakLevel(2, gr[0]);
    this->updatePeakLevel(3, gr[1]);
    this->updatePeakLevel(4, gr[2]);
    this->updatePeakLevel(5, gr[3]);
    return acc;
  }

  void update() noexcept {
    if (this->attRelMode == relative) {
      this->layout.secondaryKnobs[0].isActive = true;
      this->layout.secondaryKnobs[1].isActive = true;
    } else {
      this->layout.secondaryKnobs[0].isActive = false;
      this->layout.secondaryKnobs[1].isActive = false;
    }
    for (size_t i = 0; i < Bands::n; i++) {
      this->gain_lin[i] = NtFx::invDb(this->bands[i].settings.gain_db);
      if (this->attRelMode == relative) {
        auto tau = signal_t(1) / this->bands[i].settings.fc_hz;
        this->scs[i].settings.tAtt_ms = tau * this->attScale * 1000;
        this->scs[i].settings.tRel_ms = tau * this->relScale * 1000;
        this->layout.knobGroups[i].primaryKnobs[5].isActive = false;
        this->layout.knobGroups[i].primaryKnobs[6].isActive = false;
      } else {
        this->layout.knobGroups[i].primaryKnobs[5].isActive = true;
        this->layout.knobGroups[i].primaryKnobs[6].isActive = true;
      }
      this->scs[i].update();
      this->bands[i].update();
    }
    this->_updateMutes();
    this->uiNeedsUpdate = true;
  }

  void reset(signal_t fs) noexcept {
    for (size_t i = 0; i < Bands::n; i++) {
      this->bands[i].settings.shape = NtFx::Biquad::Shape::bpf;
      this->scs[i].reset(fs);
      this->bands[i].reset(fs);
    }
  }

  void _updateMutes() {
    this->soloAny = false;
    for (size_t i = 0; i < Bands::n; i++) {
      if (this->solos[i]) { this->soloAny = true; }
    }
  }
};
