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
#include "lib/PeakSensor.h"
#include "lib/UiSpec.h"
#include "lib/gcem.h"
#include "lib/utils.h"

#include <juce_core/juce_core.h>
#include <juce_core/system/juce_PlatformDefs.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace NtFx {
struct MeterBase : public juce::Component {
  PeakHoldSensorMono<192 * 8 * 100> peakSensor;
  Layout::MeterSpec& meterSpec;
  Layout::Spec& settings;
  std::string label { "" };
  float pad { 10 };
  float dotPad { 5 };
  float dotDiameter { 0 };
  float dotDist { 0 };
  int nDots { 14 };
  float minVal_db { 0 };
  int nActiveDotsPeak { 0 };
  float fractPeak { 0 };
  // int nActiveDotsRms { 0 };
  float peakVal_lin { 0 };
  // float rmsVal_lin { 0 };
  float opacity { 0.7f };
  float fontSize { 20 };
  int nHold_frames { 0 };
  int holdCounter_frames { 0 };
  float holdVal_db { 0 };
  int iHoldDot { 0 };
  bool hasScale { false };

  MeterBase(Layout::MeterSpec& _meterSpec, Layout::Spec& _settings)
      : meterSpec(_meterSpec), settings(_settings) {
    this->updateRelease(1);
    this->refresh();
  }
  ~MeterBase() override                  = default;
  MeterBase(const MeterBase&)            = delete;
  MeterBase& operator=(const MeterBase&) = delete;
  MeterBase(MeterBase&&)                 = delete;
  MeterBase& operator=(MeterBase&&)      = delete;

  virtual void fillDots(
      juce::Graphics& g, int i, float fillX, float fillY, float fillDiameter) {
    if (i >= this->nActiveDotsPeak) {
      auto _opacity = uint8_t(255.0f * this->opacity);
      g.setColour(juce::Colour((this->settings.foregroundColour & 0x00FFFFFF)
          | uint32_t(_opacity << 24u)));
      g.fillEllipse(fillX, fillY, fillDiameter, fillDiameter);
    }
  }

  virtual void fillFract(
      juce::Graphics& g, int i, float fillX, float fillY, float fillDiameter) {
    if (i == this->nActiveDotsPeak - 1) {
      auto _opacity = uint8_t(255.0f * this->fractPeak);
      g.setColour(juce::Colour((this->settings.foregroundColour & 0x00FFFFFF)
          | uint32_t(_opacity << 24)));
      g.fillEllipse(fillX, fillY, fillDiameter, fillDiameter);
    }
  }

  // virtual void fillRms(
  //     juce::Graphics& g, int i, float fillX, float fillY, float fillDiameter)
  //     {
  //   if (i >= this->nActiveDotsRms) {
  //     // auto _opacity = uint8_t(255.0f * this->opacity);
  //     // g.setColour(juce::Colour((this->settings.foregroundColour &
  //     0x00FFFFFF)
  //     //     | uint32_t(_opacity << 24)));
  //     g.setColour(juce::Colour(0xFFFF0000));
  //     g.fillEllipse(fillX, fillY, fillDiameter, fillDiameter);
  //   }
  // }

  virtual void drawPeakRing(
      juce::Graphics& g, int i, float fillX, float fillY, float fillDiameter) {
    if (i == this->iHoldDot && (this->meterSpec.hold_s != 0.0f)) {
      g.setColour(juce::Colour(
          this->settings.foregroundColour)); // & 0x00FFFFFF | 0x8F000000));
      g.drawEllipse(fillX, fillY, fillDiameter, fillDiameter, 1);
    }
  }

  virtual float sensor() { return peakSensor.process(this->peakVal_lin); }

  void paint(juce::Graphics& g) override {
    if (this->getWidth() <= 0) { return; }
    g.setColour(juce::Colour(this->settings.foregroundColour));
    g.setFont(this->fontSize);
    g.drawText(this->label,
        0,
        int(this->pad),
        this->getWidth(),
        int(this->fontSize),
        juce::Justification::centred);
    auto fillPad      = float(this->getWidth()) * 4.0f / 35.0f;
    auto fillDiameter = this->dotDiameter - fillPad;
    if (fillDiameter < 0) { return; }
    auto fillX      = this->pad + fillPad / 2;
    this->nDots     = int((float(this->getHeight()) - 3.0f * this->dotPad)
        / (this->dotDiameter + this->dotPad));
    this->minVal_db = -float(this->nDots) * this->meterSpec.dbPrDot;
    for (int i = 0; i < this->nDots; i++) {
      auto y     = float(this->pad + (float(i) + 1.0f) * this->dotDist);
      auto fillY = y + fillPad / 2;
      g.setColour(juce::Colour(this->settings.foregroundColour));
      // TODO: Calculate the width of the line.
      g.drawEllipse(this->pad, y, this->dotDiameter, this->dotDiameter, 1);
      this->fillDots(g, i, fillX, fillY, fillDiameter);
      this->fillFract(g, i, fillX, fillY, fillDiameter);
      // this->fillRms(g, i, fillX, fillY, fillDiameter);
      this->drawPeakRing(g, i, fillX, fillY, fillDiameter);
    }
  }

  void resized() override { this->repaint(); }

  void refresh(float xPeak /**, float xRms*/) {
    this->peakVal_lin = xPeak;
    // this->rmsVal_lin  = xRms;
    this->refresh();
  }

  void refresh(bool repaint = true) {
    // ensureFinite(this->peakVal_lin);
    float ySens   = this->sensor();
    float peak_db = NtFx::db(ySens);
    // float rms_db  = NtFx::db(this->rmsVal_lin);

    if (peak_db < this->minVal_db) { peak_db = this->minVal_db; }
    if (peak_db > this->meterSpec.maxVal_db) {
      peak_db = this->meterSpec.maxVal_db;
    }
    // if (rms_db < this->minVal_db) { rms_db = this->minVal_db; }
    // if (rms_db > this->meterSpec.maxVal_db) {
    //   rms_db = this->meterSpec.maxVal_db;
    // }
    this->nActiveDotsPeak = this->calcActiveDots(peak_db);
    // this->nActiveDotsRms  = this->calcActiveDots(rms_db);
    this->refreshPeakHold(peak_db);
    this->fractPeak =
        gcem::abs(
            peak_db + float(this->nActiveDotsPeak) * this->meterSpec.dbPrDot)
        / this->meterSpec.dbPrDot;
    if (!(this->fractPeak <= 1 && this->fractPeak >= 0)) {
      this->fractPeak = 0;
    }
    auto w = float(this->getWidth());
    if (!repaint || w == 0.0f) { w = this->settings.meterWidth; }
    this->pad         = w * 2.0f / 7.0f;
    this->dotDiameter = w * 3.0f / 7.0f;
    this->dotPad      = w * 2.0f / 7.0f;
    this->dotDist     = this->dotDiameter + this->dotPad;
    if (repaint) { this->repaint(); }
  }

  void updateRelease(signal_t fs) {
    this->peakSensor.tRel_ms  = this->meterSpec.decay_s * 1000;
    this->peakSensor.tHold_ms = 100;
    this->peakSensor.reset(fs);
    this->peakSensor.update();
    this->nHold_frames =
        int(this->meterSpec.hold_s * this->settings.meterRefreshRate_hz);
  }

  virtual int calcActiveDots(float peak_db) {
    int nActiveDots =
        int((peak_db + this->meterSpec.maxVal_db - this->minVal_db)
            / this->meterSpec.dbPrDot);
    return this->nDots - nActiveDots;
  }

  virtual void refreshPeakHold(float peak_db) {
    if (peak_db > this->holdVal_db) {
      this->holdVal_db         = peak_db;
      this->iHoldDot           = this->nActiveDotsPeak - 1;
      this->holdCounter_frames = 0;
      return;
    }
    this->holdCounter_frames++;
    if (this->holdCounter_frames > this->nHold_frames) {
      this->holdCounter_frames = 0;
      this->holdVal_db         = this->minVal_db;
      this->iHoldDot           = this->nActiveDotsPeak - 1;
    }
  }
};

struct Meter : public MeterBase {
  Meter(Layout::MeterSpec& _meterSpec, Layout::Spec& _uiSpec)
      : MeterBase(_meterSpec, _uiSpec) { }
};

struct GrMeter : public MeterBase {
  GrMeter(Layout::MeterSpec& _meterSpec, Layout::Spec& _uiSpec)
      : MeterBase(_meterSpec, _uiSpec) { }
  void fillDots(juce::Graphics& g,
      int i,
      float fillX,
      float fillY,
      float fillDiameter) override {
    if (i < this->nActiveDotsPeak) {
      auto _opacity = uint8_t(255.0f * this->opacity);
      g.setColour(juce::Colour((this->settings.foregroundColour & 0x00FFFFFF)
          | uint32_t(_opacity << 24u)));
      g.fillEllipse(fillX, fillY, fillDiameter, fillDiameter);
    }
  }

  void fillFract(juce::Graphics& g,
      int i,
      float fillX,
      float fillY,
      float fillDiameter) override {
    if (i == this->nActiveDotsPeak) {
      auto _opacity = uint8_t(255.0f * this->fractPeak);
      g.setColour(juce::Colour((this->settings.foregroundColour & 0x00FFFFFF)
          | uint32_t(_opacity << 24)));
      g.fillEllipse(fillX, fillY, fillDiameter, fillDiameter);
    }
  }

  // void fillRms(juce::Graphics&, int, float, float, float) override { }

  float sensor() override {
    return 1.0f - peakSensor.process(1.0f - this->peakVal_lin);
  }

  void drawPeakRing(juce::Graphics& g,
      int i,
      float fillX,
      float fillY,
      float fillDiameter) override {
    if (i == this->iHoldDot && (this->meterSpec.hold_s != 0.0f)) {
      g.setColour(juce::Colour(
          this->settings.foregroundColour)); // & 0x00FFFFFF | 0x8F000000));
      g.drawEllipse(fillX, fillY, fillDiameter, fillDiameter, 1);
    }
  }

  int calcActiveDots(float peak_db) override {
    int nActiveDots =
        int((peak_db + this->meterSpec.maxVal_db - this->minVal_db)
            / this->meterSpec.dbPrDot);
    return this->nDots - nActiveDots - 1;
  }

  void refreshPeakHold(float peak_db) override {
    if (peak_db < this->holdVal_db) {
      this->holdVal_db         = peak_db;
      this->iHoldDot           = this->nActiveDotsPeak - 1;
      this->holdCounter_frames = 0;
      return;
    }
    this->holdCounter_frames++;
    if (this->holdCounter_frames > this->nHold_frames) {
      this->holdCounter_frames = 0;
      this->holdVal_db         = this->meterSpec.maxVal_db;
      this->iHoldDot           = this->nActiveDotsPeak - 1;
    }
  }
};

struct MeterScale : public juce::Component {
  MeterBase& meter;
  MeterScale(MeterBase& m) : meter(m) { }
  void paint(juce::Graphics& g) override {
    auto offset =
        this->meter.pad + this->meter.dotPad / 2 + this->meter.dotDist;
    g.setColour(juce::Colour(meter.settings.foregroundColour));
    g.setFont(this->meter.fontSize);
    for (size_t i = 0; i < size_t(this->meter.nDots); i++) {
      auto y = float(i) * this->meter.dotDist + offset;
      auto t = "- "
          + std::to_string(static_cast<int>(this->meter.meterSpec.dbPrDot
              * float(i + this->meter.meterSpec.invert)));
      g.drawText(t, 0, int(y), 1000, 10, juce::Justification::left, false);
    }
  }
  void resized() override {
    this->meter.refresh();
    this->repaint();
  }
};

struct StereoMeterBase : public juce::Component {
  float fontSize { 0 };
  float uiScale { 1 };
  bool hasScale { false };
  bool onlyShowLeft { false };

  StereoMeterBase()                                     = default;
  ~StereoMeterBase() override                           = default;
  StereoMeterBase(const StereoMeterBase&)               = delete;
  StereoMeterBase& operator=(const StereoMeterBase&)    = delete;
  StereoMeterBase(StereoMeterBase&&)                    = delete;
  StereoMeterBase& operator=(StereoMeterBase&&)         = delete;
  virtual MeterBase& leftMeter() noexcept               = 0;
  virtual MeterBase& rightMeter() noexcept              = 0;
  virtual void refresh(stereo_t xPeak /*, Audio xRms*/) = 0;
  virtual void updateRelease(signal_t fs)               = 0;
  virtual int labelHeight() const noexcept              = 0;
};

template <typename T>
struct StereoMeter : public StereoMeterBase {
  T l;
  T r;
  Layout::Spec& settings;
  juce::Label label;

  StereoMeter(Layout::MeterSpec& meterSpec, Layout::Spec& _settings)
      : StereoMeterBase(), l(meterSpec, _settings), r(meterSpec, _settings),
        settings(_settings), label(meterSpec.name, meterSpec.name) {
    this->addAndMakeVisible(this->label);
    this->addAndMakeVisible(this->l);
    this->addAndMakeVisible(this->r);
    this->l.label = "L";
    this->r.label = "R";
  }
  void resized() override {
    this->updateUi();
    this->repaint();
  }
  void updateUi() {
    this->l.fontSize = this->fontSize;
    this->r.fontSize = this->fontSize;
    auto area        = getLocalBounds();
    if (this->onlyShowLeft) {
      this->l.setBounds(area);
      this->l.label = this->l.meterSpec.name;
      return;
    }
    auto labelArea =
        area.removeFromTop(int(this->l.settings.labelHeight * this->uiScale));
    this->label.setFont(juce::FontOptions(this->fontSize));
    this->label.setBounds(labelArea);
    this->label.setJustificationType(juce::Justification::centredBottom);
    auto lArea = area.removeFromLeft(area.getWidth() / 2);
    this->l.setBounds(lArea);
    this->r.setBounds(area);
  }
  void refresh(stereo_t xPeak /*, Audio xRms*/) override {
    this->l.refresh(xPeak.l /*, xRms.l*/);
    this->r.refresh(xPeak.r /*, xRms.r*/);
  }
  MeterBase& leftMeter() noexcept override { return this->l; }
  MeterBase& rightMeter() noexcept override { return this->r; }
  void updateRelease(signal_t fs) override {
    this->l.updateRelease(fs);
    this->r.updateRelease(fs);
  }
  int labelHeight() const noexcept override { return this->label.getHeight(); }
};

struct MeterGroup : public juce::Component {
  std::vector<std::unique_ptr<StereoMeterBase>> meters;
  std::vector<std::unique_ptr<MeterScale>> scales;
  int nChs { 2 };
  MeterGroup(Layout::Spec& uiSpec, std::vector<Layout::MeterSpec>& meterSpecs) {
    for (auto& spec : meterSpecs) {
      std::unique_ptr<StereoMeterBase> meter;
      if (spec.invert) {
        meter = std::make_unique<StereoMeter<GrMeter>>(spec, uiSpec);
      } else {
        meter = std::make_unique<StereoMeter<Meter>>(spec, uiSpec);
      }
      this->addAndMakeVisible(meter.get());
      if (spec.hasScale) {
        meter->hasScale = true;
        auto scale      = std::make_unique<MeterScale>(meter->leftMeter());
        this->addAndMakeVisible(scale.get());
        scales.push_back(std::move(scale));
      }
      meters.push_back(std::move(meter));
    }
  }
  void resized() override {
    this->updateUi();
    this->repaint();
  }
  virtual void setFontSize(float size) {
    for (auto& m : this->meters) { m->fontSize = size; }
  }
  void refresh(size_t idx, stereo_t xPeak /*, Audio xRms*/) {
    this->meters[idx]->refresh(xPeak /*, xRms*/);
  }
  void updateUi() noexcept {
    auto area       = this->getLocalBounds();
    auto totalWidth = area.getWidth();
    auto scaleWidth = totalWidth
        / (int(this->meters.size()) * this->nChs + int(this->scales.size()));
    auto meterWidth = scaleWidth * this->nChs;
    size_t iScale   = 0;
    for (auto& m : this->meters) {
      m->setBounds(area.removeFromLeft(meterWidth));
      if (m->hasScale) {
        auto scaleArea = area.removeFromLeft(scaleWidth);
        scaleArea.removeFromTop(m->labelHeight());
        this->scales[iScale++]->setBounds(scaleArea);
      }
    }
  }
  void setUiScale(float uiScale) {
    for (auto& m : this->meters) { m->uiScale = uiScale; }
  }
  void setOnlyShowLeft(bool onlyShowLeft) {
    for (auto& m : this->meters) { m->onlyShowLeft = onlyShowLeft; }
    if (onlyShowLeft) { this->nChs = 1; }
  }
  void updateRelease(signal_t fs) {
    for (auto& m : this->meters) { m->updateRelease(fs); }
  }
  float getMinimalWidth() const noexcept {
    if (!this->meters.size()) { return 0; }
    return this->meters[0]->leftMeter().settings.meterWidth
        * (float(this->meters.size()) * float(this->nChs)
            + float(this->scales.size()));
  }
};
} // namespace NtFx
