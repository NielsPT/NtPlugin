
#include "lib/ComponentTest.h"
#include "plugins/ntUtils.h"
#include <memory>

int main() {
  auto set = NtFx::ComponentTestSet(std::string(testFileBaseName(__FILE__)));
  auto bypass_        = std::make_unique<ntUtils>();
  auto& bypass        = *bypass_;
  bypass.bypassEnable = true;
  NTFX_ADD_TEST(set, bypass, "impulse");

  auto defaults_ = std::make_unique<ntUtils>();
  auto& defaults = *defaults_;
  NTFX_ADD_TEST(set, defaults, "impulse");

  auto delay_       = std::make_unique<ntUtils>();
  auto& delay       = *delay_;
  delay.dl.t_ms     = 10;
  delay.delayEnable = true;
  NTFX_ADD_TEST(set, delay, "impulse");

  auto flipPhase_     = std::make_unique<ntUtils>();
  auto& flipPhase     = *flipPhase_;
  flipPhase.flipPhase = true;
  NTFX_ADD_TEST(set, flipPhase, "impulse");

  auto hpfEnable_     = std::make_unique<ntUtils>();
  auto& hpfEnable     = *hpfEnable_;
  hpfEnable.hpfEnable = true;
  hpfEnable.hpf.fc_hz = 200;
  NTFX_ADD_TEST(set, hpfEnable, "impulse");

  auto allOn_            = std::make_unique<ntUtils>();
  auto& allOn            = *allOn_;
  allOn.clipEnable       = true;
  allOn.softClip.gain_db = 0;
  allOn.hpfEnable        = true;
  allOn.hpf.fc_hz        = 200;
  allOn.delayEnable      = true;
  allOn.dl.t_ms          = 5;
  allOn.flipPhase        = true;
  NTFX_ADD_TEST(set, allOn, "impulse");
  return set.runAllTests();
}
