#pragma once

#include "lib/Audio.h"
#include "lib/Biquad.h"
#include "lib/Delay.h"
#include "lib/Plugin.h"
#include "lib/SoftClip.h"
#include "lib/utils.h"

struct ntUtils final : public NtFx::Plugin {
  NtFx::Delay::Short<10.0> dl;
  NtFx::Biquad::ButterHpfThird hpf;
  NtFx::Clip::Soft5 softClip;
  signal_t gain_db { 0 };
  signal_t gain_lin { 1 };
  bool flipPhase { false };
  bool delayEnable { false };
  bool hpfEnable { false };
  bool clipEnable { false };
  bool bypassEnable { false };

  ntUtils() {
    this->primaryKnobs = {
      { &this->dl.t_ms, "Delay Time", " ms", 0, 10 },
      { &this->hpf.fc_hz, "HPF Frequency", " Hz", 0, 2000, 200 },
      { &this->softClip.gain_db, "Drive", " dB", -24, 24 },
    };
    this->toggles = {
      { &this->flipPhase, "Phase" },
      { &this->delayEnable, "Delay" },
      { &this->hpfEnable, "HPF" },
      { &this->clipEnable, "Clip" },
      { .p_val = &this->bypassEnable, .name = "Bypass" },
    };
    this->secondaryKnobs = {
      { &this->hpf.cascade.settings[0].q, "HPF Q", "", 0.5, 2, 1 },
      { &this->gain_db, "Trim", " dB", -24, 24 },
    };
    this->softClip.gain_db = -24;
    this->updateDefaults();
  }

  stereo_t process(stereo_t x) noexcept override {
    auto yDl = this->dl.process(x);
    this->updatePeakLevel(0, x);
    if (this->bypassEnable) {
      this->updatePeakLevel(1, x);
      return x;
    }
    auto y = x;
    if (this->delayEnable) { y = yDl; }
    if (this->hpfEnable) { y = this->hpf.process(y); }
    if (this->clipEnable) { y = this->softClip.process(y); }
    if (this->flipPhase) { y = -y; }
    y *= this->gain_lin;
    this->updatePeakLevel(1, y);
    return y;
  }

  void update() noexcept override {
    if (this->delayEnable) {
      this->activateParameter("Delay Time");
    } else {
      this->deactivateParameter("Delay Time");
    }
    if (this->hpfEnable) {
      this->activateParameter("HPF Frequency");
      this->activateParameter("HPF Q");
    } else {
      this->deactivateParameter("HPF Frequency");
      this->deactivateParameter("HPF Q");
    }
    if (this->clipEnable) {
      this->activateParameter("Drive");
    } else {
      this->deactivateParameter("Drive");
    }
    this->gain_lin = NtFx::invDb(this->gain_db);
    this->dl.update();
    this->hpf.update();
    this->softClip.update();
  }

  void reset(signal_t fs) noexcept override {
    this->_fs = fs;
    this->dl.reset(fs);
    this->hpf.reset(fs);
    this->softClip.reset(fs);
    this->update();
  }
};
