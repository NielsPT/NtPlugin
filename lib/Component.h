#pragma once

/**
 * @file Component.h
 * @author Niels Thøgersen (niels.thoegersen@gmail.com)
 * @brief Base class for Audio components. Defines the general interface of the
 * NTplugin framework.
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
 *
 * You are free to download, build and use this code for commercial
 * purposes. Just don't resell it or a build of it, modified or otherwise.
 */

#include "lib/Audio.h"

namespace NtFx {
/**
 * @brief Base class for audio components in NtPlugin. All processors adhere
 to
 * this interface.
 *
 * @tparam signal_t Datatype for audio signals.
 */
template <typename audio_t>
struct ComponentBase {
  /**
   * @brief Sample rate of component.
   *
   */
  signal_t _fs { 1 };

  /**
   * @brief Called for every sample as audio is processed.
   *
   * @param x T Input
   * @return T output.
   */
  virtual audio_t process(audio_t x) noexcept = 0;

  /**
   * @brief Called when ever a parameter (knob or toggle) changes. Update
   your
   * coefficients here.
   *
   */
  virtual void update() noexcept { }

  /**
   * @brief Called when the plugin loads and when ever the samplerate or
   buffer
   * size changes.
   *
   * @param fs Sample rate. If you need it for calculateCoeffs, store it.
   */
  virtual void reset(signal_t fs) noexcept {
    this->_fs = fs;
    this->update();
  }
};

/**
 * @brief Wraps two objects of type Component<signal_t> as a
 * Component<stereo_t> and calls through the both objects.
 *
 * @tparam signal_t Datatype for signal. Must be a floating point type.
 * @tparam component_t Type of Component to wrap.
 */
template <typename component_t>
struct ComponentWrapper : public ComponentBase<stereo_t> {
  ComponentWrapper(component_t* _c) : c(_c) { }
  component_t* c;
  stereo_t process(stereo_t x) noexcept override {
    return { this->c->process(x) };
  }
  void update() noexcept override { this->c->update(); }
  void reset(signal_t fs) noexcept override {
    this->c->reset(fs);
    this->update();
  }
};

/**
 * @brief Wraps two objects of type Component<signal_t> as a
 * Component<stereo_t> and calls through the both objects.
 *
 * @tparam signal_t Datatype for signal. Must be a floating point type.
 * @tparam component_t Type of Component to wrap.
 */
template <typename signal_t, typename component_t>
struct StereoComponent {
  component_t l;
  component_t r;

  stereo_t process(stereo_t x) noexcept {
    return { this->l.process(x.l), this->r.process(x.r) };
  }

  void update() noexcept {
    this->l.update();
    this->r.update();
  }

  void reset(signal_t fs) noexcept {
    this->l.reset(fs);
    this->r.reset(fs);
    this->update();
  }
};
} // namespace NtFx
