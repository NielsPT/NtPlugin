#pragma once
/**
 * @file ntGate.h
 * @brief Niose gate.
 * @author Niels Thøgersen
 * @copyright Copyright (C) 2026 Niels Thøgersen, NTlyd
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
#include "lib/Biquad.h"
#include "lib/Comp.h"
#include "lib/Delay.h"
#include "lib/DynamicFilter.h"
#include "lib/GateSc.h"
#include "lib/Plugin.h"

struct ntGate final : public NtFx::Plugin {
  enum ScMode { internal, external, ignore };
  NtFx::Gate::Sc sc;
  NtFx::Gate::Sc scHf;
  NtFx::Comp::PeakSideChainLin ignoreSc;
  NtFx::DynamicFilter::ShelfFixedPoles<> flt;
  NtFx::Biquad::EqBand hpf;
  NtFx::Biquad::EqBand lpf;
  NtFx::Delay::Long<10.0> dl;
  int scMode { 0 };
  bool bypassEnable { false };
  bool scListenEnable { false };
  bool hfAccelEnable { false };
  bool lookaheadEnable { true };
  bool latencyCompEnable { true };

  ntGate() {
    this->primaryKnobs = {
      {
          .p_val  = &this->sc.settings.thresh_db,
          .name   = "Threshold",
          .suffix = " dB",
          .minVal = -60,
          .maxVal = 0,
      },
      {
          .p_val  = &this->sc.settings.range_db,
          .name   = "Range",
          .suffix = " dB",
          .minVal = -60,
          .maxVal = -0.0,
      },
      {
          .p_val    = &this->sc.settings.tAtt_ms,
          .name     = "Attack",
          .suffix   = " ms",
          .minVal   = 0.01,
          .maxVal   = 100,
          .midPoint = 10,
      },
      {
          .p_val    = &this->sc.settings.tHold_ms,
          .name     = "Hold",
          .suffix   = " ms",
          .minVal   = 0.01,
          .maxVal   = 1000.0,
          .midPoint = 100,
      },
      {
          .p_val    = &this->sc.settings.tRel_ms,
          .name     = "Release",
          .suffix   = " ms",
          .minVal   = 10.0,
          .maxVal   = 1000.0,
          .midPoint = 100,
      },
    };
    this->secondaryKnobs = {
      {
          .p_val  = &this->dl.t_ms,
          .name   = "Lookahead",
          .suffix = " ms",
          .minVal = 0,
          .maxVal = 10,
      },
      {
          .p_val    = &this->ignoreSc.settings.thresh_db,
          .name     = "Ignore Sens",
          .suffix   = " dB",
          .minVal   = -80,
          .maxVal   = 0,
          .isActive = false,
      },
      {
          .p_val    = &this->hpf.settings.fc_hz,
          .name     = "SC HPF",
          .suffix   = " Hz",
          .minVal   = 20,
          .maxVal   = 20e3,
          .logScale = true,
      },
      {
          .p_val    = &this->lpf.settings.fc_hz,
          .name     = "SC LPF",
          .suffix   = " Hz",
          .minVal   = 20,
          .maxVal   = 20e3,
          .logScale = true,
      },
      {
          .p_val    = &this->flt.fc_hz,
          .name     = "Xover",
          .suffix   = " Hz",
          .minVal   = 200,
          .maxVal   = 20e3,
          .logScale = true,
          .isActive = false,
      },
      {
          .p_val    = &this->scHf.settings.tHold_ms,
          .name     = "HF Hold",
          .suffix   = " ms",
          .minVal   = 0.1,
          .maxVal   = 1000,
          .midPoint = 100,
          .isActive = false,
      },
      {
          .p_val    = &this->scHf.settings.tRel_ms,
          .name     = "HF Release",
          .suffix   = " ms",
          .minVal   = 0.1,
          .maxVal   = 1000,
          .midPoint = 100,
          .isActive = false,
      },
    };
    this->toggles = {
      { .p_val = &this->scListenEnable, .name = "SC Listen" },
      { .p_val = &this->hfAccelEnable, .name = "Dual Band" },
      { .p_val = &this->bypassEnable, .name = "Bypass" },
    };
    this->radioButtons = {
      {
          .p_val   = (int*)&this->scMode,
          .name    = "Side Chain",
          .options = { "Internal", "External", "Ignore" },
      },
    };
    this->meters = {
      { .name = "IN" /*, .addRms = true */ },
      { .name = "OUT", .hasScale = true /*, .addRms = true */ },
      { .name = "GR", .dbPrDot = 1, .invert = true },
      { .name = "HF GR", .dbPrDot = 1, .invert = true, .hasScale = true },
    };
    this->sc.settings.tAtt_ms            = 1;
    this->ignoreSc.settings.knee_db      = 3;
    this->ignoreSc.settings.ratio        = 20;
    this->ignoreSc.settings.tAtt_ms      = 0.1;
    this->ignoreSc.settings.tRel_ms      = 20;
    this->ignoreSc.settings.tPeakHold_ms = 10;
    this->ignoreSc.settings.thresh_db    = -20;
    this->hpf.settings.fc_hz             = 200;
    this->lpf.settings.fc_hz             = 2000;
    this->dl.t_ms                        = 1;
    this->sc.settings.range_db           = -24;
    this->updateDefaults();
  }

  stereo_t process(stereo_t x) noexcept override {
    auto xDl = dl.process(x);
    this->updatePeakLevel(0, x);
    if (this->bypassEnable) {
      this->updatePeakLevel(1, x);
      this->updatePeakLevel(2, 1);
      return x;
    }
    auto xSc = x;
    if (this->scMode == ScMode::external) {
      xSc = this->xSc;
    } else if (this->scMode == ScMode::ignore) {
      xSc = this->ignoreSc.process(this->xSc) * x;
    }
    // NtFx::ensureFinite(xSc);
    auto yHpf = this->hpf.process(xSc);
    auto yLpf = this->lpf.process(yHpf);
    if (this->scListenEnable) {
      this->updatePeakLevel(1, yLpf);
      return yLpf;
    }
    auto gr   = this->sc.process(yLpf);
    auto grHf = gr;
    auto xGr  = x;
    if (this->lookaheadEnable) { xGr = xDl; }
    auto y = xGr * gr;
    if (this->hfAccelEnable) {
      grHf         = this->scHf.process(yLpf);
      auto A       = grHf / gr;
      flt.gain_lin = A.absMax();
      y            = this->flt.process(xGr) * gr;
    }
    this->updatePeakLevel(1, y);
    this->updatePeakLevel(2, gr);
    this->updatePeakLevel(3, grHf);
    return y;
  }

  void update() noexcept override {
    if (this->hfAccelEnable) {
      this->activateParameter("Xover");
      this->activateParameter("HF Hold");
      this->activateParameter("HF Release");
    } else {
      this->deactivateParameter("Xover");
      this->deactivateParameter("HF Hold");
      this->deactivateParameter("HF Release");
    }
    if (this->scMode == ScMode::ignore) {
      this->activateParameter("Ignore Sens");
    } else {
      this->deactivateParameter("Ignore Sens");
    }
    this->lookaheadEnable = (this->dl.t_ms > 0);
    this->dl.update();
    if (this->latencyCompEnable) {
      this->latency = this->dl._n;
    } else {
      this->latency = 0;
    }
    this->flt.q1 = 0.6;
    this->flt.q2 = 0.6;
    this->flt.update();
    this->lpf.update();
    this->hpf.update();
    this->sc.update();
    this->ignoreSc.update();
    this->scHf.settings.thresh_db = this->sc.settings.thresh_db;
    this->scHf.settings.range_db  = this->sc.settings.range_db;
    this->scHf.settings.tAtt_ms   = this->sc.settings.tAtt_ms;
    if (this->scHf.settings.tHold_ms > this->sc.settings.tHold_ms) {
      this->scHf.settings.tHold_ms = this->sc.settings.tHold_ms;
    }
    if (this->scHf.settings.tRel_ms > this->sc.settings.tRel_ms) {
      this->scHf.settings.tRel_ms = this->sc.settings.tRel_ms;
    }
    this->scHf.update();
  }

  void reset(signal_t fs) noexcept override {
    this->_fs = fs;
    this->dl.reset(fs);
    this->sc.reset(fs);
    this->scHf.reset(fs);
    this->hpf.settings.shape = NtFx::Biquad::Shape::hpf;
    this->hpf.reset(fs);
    this->lpf.settings.shape = NtFx::Biquad::Shape::lpf;
    this->lpf.reset(fs);
    this->flt.reset(fs);

    this->ignoreSc.reset(fs);
    this->update();
  }
};
