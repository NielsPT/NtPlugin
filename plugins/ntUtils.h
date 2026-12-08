#pragma once

#include "lib/Audio.h"
#include "lib/Biquad.h"
#include "lib/Delay.h"
#include "lib/Plugin.h"
#include "lib/SoftClip.h"
#include "lib/utils.h"

struct ntUtils : public NtFx::Plugin {
  NtFx::Delay::Short<10.0> dl;
  NtFx::Biquad::ButterHpfThird hpf;
  NtFx::Clip::Soft3 clip3;
  NtFx::Clip::Soft5 clip5;
  signal_t gain_db { 0 };
  signal_t gain_lin { 1 };
  int clipOrder { 1 };
  bool phL { false };
  bool phR { false };
  bool delayEnable { false };
  bool hpfEnable { false };
  bool clipEnable { false };
  bool bypassEnable { false };

  ntUtils() {
    this->layout.primaryKnobs = {
      { &this->dl.t_ms, "Delay Time", " ms", 0, 10 },
      { &this->hpf.fc_hz, "HPF Frequency", " Hz", 0, 2000, 200 },
      { &this->clip5.base.gain_db, "Drive", " dB", -24, 24 },
    };
    this->layout.toggleSets = {
      {
          "Settings",
          {
              { &this->delayEnable, "Delay" },
              { &this->hpfEnable, "HPF" },
              { &this->clipEnable, "Clip" },
          },
      },
    };
    this->layout.secondaryKnobs = {
      { &this->hpf.cascade.settings[0].q, "HPF Q", "", 0.5, 2, 1 },
      { &this->gain_db, "Trim", " dB", -24, 24 },
    };
    this->layout.radioButtons = {
      { &this->clipOrder, "Clip Mode", { "Third", "Fifth" } },
    };
    this->layout.toggles = {
      { &this->phL, "Phase L" },
      { &this->phL, "Phase R" },
      { &this->bypassEnable, "Bypass" },
    };
    this->clip5.base.gain_db = -24;
    this->updateDefaults();
  }

  stereo_t process(stereo_t x) noexcept {
    auto yDl = this->dl.process(x);
    this->updatePeakLevel(0, x);
    if (this->bypassEnable) {
      this->updatePeakLevel(1, x);
      return x;
    }
    auto y = x;
    if (this->delayEnable) { y = yDl; }
    if (this->hpfEnable) { y = this->hpf.process(y); }
    if (this->clipEnable) {
      if (this->clipOrder == 0) {
        y = this->clip3.process(y);
      } else {
        y = this->clip5.process(y);
      }
    }
    if (this->phL) { y.l = -y.l; }
    if (this->phR) { y.r = -y.r; }
    y *= this->gain_lin;
    this->updatePeakLevel(1, y);
    return y;
  }

  void update() noexcept {
    this->setParameterActive("Delay Time", this->delayEnable);
    this->setParameterActive("HPF Frequency", this->hpfEnable);
    this->setParameterActive("HPF Q", this->hpfEnable);
    this->setParameterActive("Drive", this->clipEnable);
    this->setParameterActive("Clip Mode", this->clipEnable);
    this->gain_lin = NtFx::invDb(this->gain_db);
    this->dl.update();
    this->hpf.update();
    this->clip5.update();
  }

  void reset(signal_t fs) noexcept {
    this->dl.reset(fs);
    this->hpf.reset(fs);
    this->setParameterActive("Phase R", this->monoMode);
  }
};
