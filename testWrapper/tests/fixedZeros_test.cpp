#include "lib/Biquad.h"
#include "lib/ComponentTest.h"
#include "lib/DynamicFilter.h"
#include <array>
#include <cstddef>
#include <memory>

int main() {
  auto set = NtFx::ComponentTestSet(std::string(testFileBaseName(__FILE__)));
  constexpr size_t n { 4 };
  std::array<std::unique_ptr<NtFx::DynamicFilter::ShelfFixedZeros<>>, n>
      filters;
  std::array<double, n> gains { 0.125, 0.25, 0.5, 0.707 };
  // for (size_t i = 0; i < n; i++) {
  //   filters[i] =
  //       std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  //   filters[i]->gain_lin = gains[i];
  //   auto x               = filters[i].get();
  //   NTFX_ADD_TEST_PTR(set, x, "impulse");
  // }
  filters[0] =
      std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  filters[0]->gain_lin = gains[0];
  auto minus18dB       = filters[0].get();
  NTFX_ADD_TEST_PTR(set, minus18dB, "impulse");
  filters[1] =
      std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  filters[1]->gain_lin = gains[1];
  auto minus12dB       = filters[1].get();
  NTFX_ADD_TEST_PTR(set, minus12dB, "impulse");
  filters[2] =
      std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  filters[2]->gain_lin = gains[2];
  auto minus6dB        = filters[2].get();
  NTFX_ADD_TEST_PTR(set, minus6dB, "impulse");
  filters[3] =
      std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  filters[3]->gain_lin = gains[3];
  auto minus3dB        = filters[3].get();
  NTFX_ADD_TEST_PTR(set, minus3dB, "impulse");
  NtFx::Biquad::Settings belSet;
  belSet.shape = NtFx::Biquad::Shape::bell;
  belSet.q     = 1;
  belSet.fc_hz = 4e3;

  auto _bell0              = std::make_unique<NtFx::Biquad::EqBand>();
  _bell0->settings         = belSet;
  _bell0->settings.gain_db = -18;
  auto& bell0              = *_bell0;
  NTFX_ADD_TEST(set, bell0, "impulse");
  auto _bell1              = std::make_unique<NtFx::Biquad::EqBand>();
  _bell1->settings         = belSet;
  _bell1->settings.gain_db = -12;
  auto& bell1              = *_bell1;
  NTFX_ADD_TEST(set, bell1, "impulse");
  auto _bell2              = std::make_unique<NtFx::Biquad::EqBand>();
  _bell2->settings         = belSet;
  _bell2->settings.gain_db = -6;
  auto& bell2              = *_bell2;
  NTFX_ADD_TEST(set, bell2, "impulse");
  auto _bell3              = std::make_unique<NtFx::Biquad::EqBand>();
  _bell3->settings         = belSet;
  _bell3->settings.gain_db = -3;
  auto& bell3              = *_bell3;
  NTFX_ADD_TEST(set, bell3, "impulse");

  // auto _fixedZeros =
  //     std::make_unique<NtFx::DynamicFilter::ShelfFixedZeros<stereo_t>>();
  // auto& fixedZeros    = *_fixedZeros;
  // fixedZeros.gain_lin = 0.25;
  // NTFX_ADD_TEST(set, fixedZeros, "impulse");
  return set.runAllTests();
}