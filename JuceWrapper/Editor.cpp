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
 * Modified from JUCE template.
 **/

#include "Editor.h"
#include "Meter.h"
#include "Processor.h"
#include "RadioButtons.h"
#include "Toggle.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include "juce_core/system/juce_PlatformDefs.h"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "lib/UiSpec.h"
#include "utils.h"
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#define lo this->proc.plug.layout

#if JUCE_WEB_BROWSER
  #include "juce_gui_extra/juce_gui_extra.h"
#endif

#if JUCE_WINDOWS
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#elif JUCE_LINUX || JUCE_MAC
  #include <dlfcn.h>
#endif

// TODO: Major refactor. There are SO many repitions in this file.
namespace {
constexpr auto NAME = std::string_view(JucePlugin_Name);
constexpr auto SPACE = std::string_view(" ");
constexpr auto VERSION = std::string_view(JucePlugin_VersionString);
constexpr auto ZERO = std::string_view("\0");
#ifdef DEBUG
constexpr auto DEBUG_STR = std::string_view(" DEBUG");
#else
constexpr auto DEBUG_STR = std::string_view("");
#endif
static constexpr auto TITLE = join_v<NAME, SPACE, VERSION, DEBUG_STR, ZERO>;

std::string _getAbsolutePathOfPlugin() {
#if JUCE_WINDOWS
  HMODULE hModule = nullptr;
  // GetModuleHandleEx is safer than GetModuleHandle(NULL)
  GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
          | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
      reinterpret_cast<LPCSTR>(&_getAbsolutePathOfPlugin),
      &hModule);

  char path[MAX_PATH] = { 0 };
  if (hModule && GetModuleFileNameA(hModule, path, MAX_PATH) > 0) {
    return std::string(path);
  }
  return "";

#elif JUCE_LINUX || JUCE_MAC
  Dl_info info;
  if (dladdr(reinterpret_cast<void*>(&_getAbsolutePathOfPlugin), &info) != 0) {
    return std::string(info.dli_fname);
  }
  return "";
#else
  return "";
#endif
}

#if JUCE_WEB_BROWSER
struct ManualWindow : public juce::DocumentWindow {
  juce::WebBrowserComponent* _browser;
  ManualWindow(const juce::String& url)
      : juce::DocumentWindow(
            "Manual", juce::Colours::black, juce::DocumentWindow::allButtons),
        _browser(new juce::WebBrowserComponent()) {
    this->setContentOwned(_browser, true);
    this->_browser->goToURL(url);
    this->setResizable(true, true);
    this->setVisible(true);
    this->centreWithSize(900, 600);
  }
  void closeButtonPressed() override {
    delete this->_browser;
    delete this;
  }
};
#endif

void _openManualInBrowser() {
  auto binPath = _getAbsolutePathOfPlugin();
  std::replace(binPath.begin(), binPath.end(), '\\', '/');
  size_t pos = binPath.find("/Contents/");

  if (pos == std::string::npos) {
    juce::NativeMessageBox::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon,
        "Error",
        "Failed to open manual.");
    return;
  }

  auto bundlePath = binPath.substr(0, pos);
  auto manPath = bundlePath + "/Contents/Resources/manual.html";
  std::string url;
  if (!std::filesystem::exists(manPath)) {
    DBG(NTFX_PLUGIN_NAME + ": Manual not found at '" + manPath
        + "'. Redirecting to NTlyd website.");
    url = "https://www.ntlyd.dk/ntfx/manuals/index.html";
  } else {
    DBG(NTFX_PLUGIN_NAME + ": Opening manual at '" + manPath + "'.");
    url = "file://" + manPath;
  }
#if JUCE_WEB_BROWSER
  new ManualWindow(url);
#else
  juce::String cmd = "xdg-open ";
  #if JUCE_MAC
  cmd = "open ";
  #elif JUCE_WINDOWS
  cmd = "start msedge ";
  #endif
  auto st = cmd + url;
  system(st.toRawUTF8());
#endif
}
}

enum TitleBarDropDowns { e_uiScale, e_theme, e_oversampling };
int NtFx::RadioButtonSet::_s_id { 0 };

Editor::Editor(Processor& p)
    : AudioProcessorEditor(&p), proc(p),
      meters(proc.plug.layout.spec, proc.plug.layout.meters), helpButton("?") {
  this->_updateColours();
  for (auto& k : lo.primaryKnobs) { this->_initPrimaryKnob(k); }
  for (auto& k : lo.secondaryKnobs) { this->_initSecondaryKnob(k); }
  for (size_t i = 0; i < lo.knobGroups.size(); i++) {
    this->_initKnobGroup(i, lo.knobGroups[i]);
  }
  for (auto& t : lo.toggles) { this->_makeToggle(t); }
  for (auto& g : lo.toggleSets) { this->_initToggleGroup(g); }
  for (auto& d : lo.dropdowns) { this->_initDropDown(d); }
  for (auto& d : lo.radioButtons) { this->_initRadioButton(d); }
  for (auto& d : this->proc.titleBarSpec.dropdowns) {
    this->_initDropDown(d, true);
  }

  auto title = std::string(TITLE);
  this->pluginNameLabel.setText(
      title, juce::NotificationType::dontSendNotification);
  this->pluginNameLabel.setJustificationType(juce::Justification::right);
  this->addAndMakeVisible(this->pluginNameLabel);

  this->_initWindowSize();
  this->_updateUiScale();
  this->_updateOversampling();
  this->_updateTheme();

  this->helpButton.addListener(this);
  this->addAndMakeVisible(this->helpButton);
  this->addAndMakeVisible(this->meters);
  this->startTimerHz(int(lo.spec.meterRefreshRate_hz));
  this->isInitialized = true;
  this->_updateUi();
}

Editor::~Editor() {
  for (auto& toggle : this->toggles) { toggle->setLookAndFeel(nullptr); }
  for (auto& slider : this->primaryKnobs) { slider->setLookAndFeel(nullptr); }
  for (auto& slider : this->secondaryKnobs) { slider->setLookAndFeel(nullptr); }
}

void Editor::_initDropDown(
    NtFx::Layout::DropdownSpec& spec, bool addToTitleBar) {
  auto p_box = std::make_unique<juce::ComboBox>();
  p_box->setTitle(spec.name);
  for (size_t i = 0; i < spec.options.size(); i++) {
    p_box->addItem(spec.options[i], int(i + 1));
  }
  p_box->setLookAndFeel(&this->dropDownLookAndFeel);
  p_box->setName(spec.name);
  p_box->addListener(this);
  p_box->setSelectedItemIndex(2, juce::NotificationType::dontSendNotification);
  this->addAndMakeVisible(*p_box);
  auto p_label = this->_makeLabel(spec.name);
  this->dropDownAttachments.emplace_back(
      new juce::AudioProcessorValueTreeState::ComboBoxAttachment(
          this->proc._paramLayout,
          NtFx::spacesToUnderscores(spec.name),
          *p_box));
  if (addToTitleBar) {
    p_box->setColour(
        juce::ComboBox::ColourIds::backgroundColourId, juce::Colours::darkgrey);
    p_box->setColour(
        juce::ComboBox::ColourIds::textColourId, juce::Colours::white);
    this->titleBarDropDowns.push_back(std::move(p_box));
    this->titleBarDropDownLabels.push_back(std::move(p_label));
  } else {
    this->dropDowns.push_back(std::move(p_box));
    this->dropDownLabels.push_back(std::move(p_label));
  }
}

void Editor::_initRadioButton(NtFx::Layout::RadioButtonSetSpec& spec) {
  auto group = this->_makeSmallToggleSet<NtFx::RadioButtonSet>(spec);
  for (size_t i = 0; i < spec.options.size(); i++) {
    this->toggleAttachments.emplace_back(
        new juce::AudioProcessorValueTreeState::ButtonAttachment(
            this->proc._paramLayout,
            NtFx::mangleName("rb", spec.name, spec.options[i]),
            *group->toggles[i].get()));
  }
  this->radioButtons.push_back(std::move(group));
  auto p_label = this->_makeLabel(spec.name);
  this->radioButtonLabels.push_back(std::move(p_label));
}

void Editor::_initToggleGroup(NtFx::Layout::ToggleSetSpec& r_spec) {
  auto group = this->_makeSmallToggleSet<NtFx::ToggleSet>(r_spec);
  for (size_t i = 0; i < r_spec.toggles.size(); i++) {
    this->toggleAttachments.emplace_back(
        new juce::AudioProcessorValueTreeState::ButtonAttachment(
            this->proc._paramLayout,
            NtFx::mangleName("tg", r_spec.name, r_spec.toggles[i].name),
            *group->toggles[i].get()));
  }
  this->toggleSets.push_back(std::move(group));
  auto p_label = this->_makeLabel(r_spec.name);
  this->toggleSetLabels.push_back(std::move(p_label));
}

template <typename T, typename spec_t>
std::unique_ptr<T> Editor::_makeSmallToggleSet(spec_t& r_spec) {
  auto group = std::make_unique<T>(r_spec, lo.spec);
  group->setTitle(r_spec.name);
  group->setName(r_spec.name);
  group->addChangeListener(this);
  group->setColour(juce::Label::ColourIds::textColourId, juce::Colours::white);
  this->addAndMakeVisible(*group);
  return group;
}

void Editor::_initPrimaryKnob(NtFx::Layout::KnobSpec& r_spec) {
  auto name = NtFx::spacesToUnderscores(r_spec.name);
  auto p_knob = std::make_unique<juce::Slider>(name);
  auto p_label = this->_makeLabel(name);
  this->_initKnob(r_spec, p_knob);
  this->primaryKnobs.push_back(std::move(p_knob));
  this->primaryKnobLabels.push_back(std::move(p_label));
}

void Editor::_initSecondaryKnob(NtFx::Layout::KnobSpec& r_spec) {
  auto name = NtFx::spacesToUnderscores(r_spec.name);
  auto p_knob = std::make_unique<juce::Slider>(name);
  auto p_label = this->_makeLabel(name);
  this->_initKnob(r_spec, p_knob);
  this->secondaryKnobs.push_back(std::move(p_knob));
  this->secondaryKnobLabels.push_back(std::move(p_label));
}

void Editor::_initKnobGroup(
    size_t iGroup, NtFx::Layout::KnobGroupSpec& r_spec) {
  this->knobGroups.push_back({ });
  this->groupKnobLabels.push_back({ });
  auto p_label = this->_makeLabel(r_spec.name);
  this->knobGroupLabels.push_back(std::move(p_label));
  for (size_t i = 0; i < r_spec.primaryKnobs.size(); i++) {
    this->_initGroupKnob(iGroup, r_spec.primaryKnobs[i]);
  }
}

void Editor::_initGroupKnob(size_t iGroup, NtFx::Layout::KnobSpec& r_spec) {
  auto p_knob = std::make_unique<juce::Slider>(
      NtFx::mangleName("kg", lo.knobGroups[iGroup].name, r_spec.name));
  auto p_label = this->_makeLabel(r_spec.name);
  this->_initKnob(r_spec, p_knob);
  this->knobGroups[iGroup].push_back(std::move(p_knob));
  this->groupKnobLabels[iGroup].push_back(std::move(p_label));
}

void Editor::_initKnob(
    NtFx::Layout::KnobSpec& r_spec, std::unique_ptr<juce::Slider>& r_slider) {
  if (!r_spec.p_val) { return; }
  r_slider->setLookAndFeel(&this->knobLookAndFeel);
  r_slider->setTextValueSuffix(r_spec.suffix);
  r_slider->setSliderStyle(juce::Slider::SliderStyle::Rotary);
  r_slider->addListener(this);
  this->addAndMakeVisible(r_slider.get());
  DBG(NTFX_PLUGIN_NAME + ": Creating attachment for slider '"
      + r_slider->getName() + "'.");
  this->knobAttachments.emplace_back(
      new juce::AudioProcessorValueTreeState::SliderAttachment(
          this->proc._paramLayout, r_slider->getName(), *r_slider));
  r_slider->setRange(r_spec.minVal, r_spec.maxVal);
  if (r_spec.midPoint != 0.0) {
    r_slider->setSkewFactorFromMidPoint(r_spec.midPoint);
  }
}

void Editor::_makeToggle(NtFx::Layout::ToggleSpec& r_spec) {
  auto p_toggle =
      std::make_unique<NtFx::Toggle>(NtFx::spacesToUnderscores(r_spec.name));
  if (r_spec.p_val != nullptr) { this->_initToggle(p_toggle.get(), r_spec); }
  this->toggles.push_back(std::move(p_toggle));
}

void Editor::_initToggle(
    NtFx::Toggle* p_toggle, NtFx::Layout::ToggleSpec& r_spec) {
  this->addAndMakeVisible(p_toggle);
  p_toggle->setClickingTogglesState(true);
  p_toggle->setToggleable(true);
  p_toggle->addListener(this);
  p_toggle->setButtonText(r_spec.name);
  this->toggleAttachments.emplace_back(
      new juce::AudioProcessorValueTreeState::ButtonAttachment(
          this->proc._paramLayout,
          NtFx::spacesToUnderscores(r_spec.name),
          *p_toggle));
}

void Editor::_initWindowSize() {
  size_t nRows { 0 };
  size_t nCols { 0 };
  this->_calcSliderRowsCols(this->primaryKnobs.size(),
      nRows,
      nCols,
      size_t(lo.spec.maxRows),
      size_t(lo.spec.maxColumns));
  this->_initWindowWidth(int(nCols));
  this->_initWindowHeight(int(nRows));
}

void Editor::_initWindowWidth(int nCols) {
  float pad = 4.0f;
  float minDropDownWidth = 0;
  float titleBarWidth = 0;
  for (size_t i = 0; i < this->proc.titleBarSpec.dropdowns.size(); i++) {
    for (auto option : this->proc.titleBarSpec.dropdowns[i].options) {
      auto w =
          juce::TextLayout::getStringWidth(juce::AttributedString(option)) + 50;
      if (w > minDropDownWidth) { minDropDownWidth = w; }
    }
  }
  for (size_t i = 0; i < this->proc.titleBarSpec.dropdowns.size(); i++) {
    auto labelWidth = juce::TextLayout::getStringWidth(
        juce::AttributedString(this->proc.titleBarSpec.dropdowns[i].name));
    titleBarWidth += minDropDownWidth + labelWidth;
  }
  titleBarWidth += pad * 2;
  float width = 0;
  if (lo.spec.includeMeters) { width += this->meters.getMinimalWidth(); }
  if (lo.radioButtons.size() || lo.toggleSets.size()) {
    width += lo.spec.radioButtonAreaWidth;
  }
  auto primKnobsWidth = float(nCols) * lo.spec.knobWidth;
  primKnobsWidth += 2 * lo.spec.pad;
  auto secKnobWidth =
      float(lo.secondaryKnobs.size()) * lo.spec.secondaryKnobWidth
      + 4.0f * this->_pad;
  this->knobGroupWidth = 0;
  for (auto& g : lo.knobGroups) {
    if (int(g.primaryKnobs.size()) > lo.spec.nGroupRows) {
      this->knobGroupWidth += lo.spec.groupWidth;
    } else {
      this->knobGroupWidth += lo.spec.groupWidth * 0.5f + lo.spec.groupPad;
    }
  }
  this->knobGroupWidth += 2 * lo.spec.groupPad;
  auto mainAreaWidth = primKnobsWidth + this->knobGroupWidth;
  width += gcem::max(mainAreaWidth, secKnobWidth);
  this->unscaledWindowWidth = int(gcem::max(titleBarWidth, width));
}

void Editor::_initWindowHeight(int nRows) {
  auto height = 0.0f;
  if (lo.spec.includeTitleBar) { height += lo.spec.titleBarHeight; }
  auto primHeight = float(nRows) * lo.spec.knobWidth * lo.spec.knobHeightRatio;
  height += primHeight;
  if (lo.secondaryKnobs.size() != 0) { height += lo.spec.secondaryKnobHeight; }
  if (lo.toggles.size() || lo.dropdowns.size()) {
    height += lo.spec.toggleHeight;
  }
  if (lo.knobGroups.size()) {
    height += lo.spec.labelHeight;
    float heightLargestGroup { 0 };
    for (auto& g : lo.knobGroups) {
      auto n = int(g.primaryKnobs.size());
      float heightCurrGroup { 0 };
      if (n <= lo.spec.nGroupRows) {
        heightCurrGroup +=
            (lo.spec.groupKnobHeight + lo.spec.groupPad) * float(n);
      } else {
        heightCurrGroup += (lo.spec.groupKnobHeight + lo.spec.groupPad)
            * float(int(n / 2) + n % 2);
        if (!(n % 2)) { heightCurrGroup += lo.spec.groupEvenColOffset; }
      }
      if (heightCurrGroup > heightLargestGroup) {
        heightLargestGroup = heightCurrGroup;
      }
    }

    float groupsHeight = heightLargestGroup;
    groupsHeight += lo.spec.labelHeight;
    groupsHeight += lo.spec.groupPad * 2;
    if (groupsHeight > primHeight) { height += groupsHeight - primHeight; }
  }
  if (lo.spec.minWindowHeight > height) { height = lo.spec.minWindowHeight; }
  this->unscaledWindowHeight = int(height);
}

void Editor::_calcSliderRowsCols(size_t nKnobs,
    size_t& nRows,
    size_t& nColumns,
    size_t maxRows,
    size_t maxColumns) {
  if (nKnobs > maxRows * maxColumns) {
    juce::NativeMessageBox::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon,
        "Bad Grid Layout",
        "Too many parameters. Max is " + std::to_string(maxRows * maxColumns)
            + ".");
    return;
  }
  size_t bestRows = 1;
  auto bestColumns = nKnobs;
  auto minCells = std::numeric_limits<size_t>::max();
  for (size_t r = 1; r <= maxRows; ++r) {
    auto c = (nKnobs + r - 1) / r;
    if (c > maxColumns) { continue; }
    auto cells = r * c;
    if (cells < minCells) {
      minCells = cells;
      bestRows = r;
      bestColumns = c;
    }
  }
  nRows = bestRows;
  nColumns = bestColumns;
}

void Editor::paint(juce::Graphics& g) {
  g.fillAll(juce::Colour(lo.spec.backgroundColour));
  g.setColour(juce::Colours::darkgrey);
  for (size_t i = 0; i < grayAreas.size(); i++) {
    g.fillRect(this->grayAreas[i]);
  }
  float pad = 15;
  g.setColour(juce::Colour(lo.spec.foregroundColour));
  for (auto area : this->borderedAreas) {
    g.drawRoundedRectangle(area.toFloat(), pad * this->uiScale, this->uiScale);
  }
}

void Editor::resized() {
  DBG(NTFX_PLUGIN_NAME + ": Resized");
  this->_updateUi();
}

void Editor::_updateUi() {
  if (!this->isInitialized) { return; }
  this->grayAreas.clear();
  this->borderedAreas.clear();
  this->knobLookAndFeel.fontSize = lo.spec.defaultFontSize * this->uiScale;
  this->knobLookAndFeel.uiScale = this->uiScale;
  this->dropDownLookAndFeel.fontSize =
      lo.spec.defaultFontSize * this->uiScale * this->titleBarScale;
  this->dropDownLookAndFeel.uiScale = this->uiScale * this->titleBarScale;
  auto area = this->getLocalBounds();
  if (lo.spec.includeTitleBar) { this->_placeTitleBar(area); }
  this->_pad = lo.spec.pad * this->uiScale;
  area.reduce(int(this->_pad), int(this->_pad));
  if (lo.spec.includeMeters && lo.meters.size() != 0) {
    this->_placeMeters(area);
  }
  if (lo.radioButtons.size() || lo.toggleSets.size()) {
    this->_placeSmallTogglesArea(area);
  }
  if (lo.toggles.size() || lo.dropdowns.size()) { this->_placeBottomRow(area); }
  if (lo.spec.includeSecondaryKnobs && lo.secondaryKnobs.size()) {
    this->_placeSecondaryKnobs(area);
  }
  if (lo.knobGroups.size()) {
    auto knobGroupArea =
        area.removeFromRight(int(this->knobGroupWidth * this->uiScale));
    this->_placeKnobGroups(knobGroupArea);
  }
  if (lo.primaryKnobs.size()) { this->_placePrimaryKnobs(area); }
  this->_conformUiSilderValues();
  this->repaint();
}

void Editor::_placeTitleBar(juce::Rectangle<int>& area) {
  int pad = int(4.0f * this->uiScale);
  auto titleBarArea =
      area.removeFromTop(int(lo.spec.titleBarHeight * this->uiScale));
  this->grayAreas.push_back(titleBarArea);
  titleBarArea.reduce(pad, pad);
  for (size_t i = 0; i < this->proc.titleBarSpec.dropdowns.size(); i++) {
    auto font = juce::FontOptions(
        lo.spec.defaultFontSize * this->uiScale * this->titleBarScale);
    auto labelWidth = (juce::TextLayout::getStringWidth(juce::AttributedString(
                          this->proc.titleBarSpec.dropdowns[i].name)))
        * this->uiScale;
    auto options = this->proc.titleBarSpec.dropdowns[i].options;
    float minDropDownWidth = 0;
    for (auto option : options) {
      auto w = juce::TextLayout::getStringWidth(juce::AttributedString(option));
      if (w > minDropDownWidth) { minDropDownWidth = w; }
    }
    auto dropDownWidth = (minDropDownWidth + 50) * this->uiScale;
    this->titleBarDropDownLabels[i]->setFont(font);
    this->titleBarDropDownLabels[i]->setColour(
        juce::Label::ColourIds::textColourId, juce::Colours::white);
    this->titleBarDropDownLabels[i]->setBounds(
        titleBarArea.removeFromLeft(int(labelWidth)));
    this->titleBarDropDowns[i]->setBounds(
        titleBarArea.removeFromLeft(int(dropDownWidth)));
  }
  this->helpButton.setBounds(titleBarArea.removeFromRight(
      int(lo.spec.titleBarHeight * this->uiScale) - 2 * pad));
  titleBarArea.removeFromRight(pad);
  this->pluginNameLabel.setFont(
      juce::FontOptions(lo.spec.defaultFontSize * this->uiScale,
          juce::Font::FontStyleFlags::italic));
  this->pluginNameLabel.setBounds(titleBarArea);
}

void Editor::_placeMeters(juce::Rectangle<int>& area) {
  this->meters.setOnlyShowLeft(this->proc.plug.monoMode);
  auto meterArea = area.removeFromLeft(
      int(float(this->meters.getMinimalWidth()) * this->uiScale));
  this->meters.setFontSize(lo.spec.defaultFontSize * this->uiScale * 0.9f);
  this->meters.setUiScale(this->uiScale);
  this->meters.updateRelease(lo.spec.meterRefreshRate_hz);
  this->meters.setBounds(meterArea);
  this->borderedAreas.push_back(meterArea);
}

void Editor::_placeSmallTogglesArea(juce::Rectangle<int>& area) {
  auto _area =
      area.removeFromRight(int(lo.spec.radioButtonAreaWidth * this->uiScale));
  this->borderedAreas.push_back(_area);
  auto pad = int(7.0f * this->uiScale);
  _area.removeFromLeft(pad);
  this->_placeSmallToggles(_area,
      lo.radioButtons.size(),
      this->radioButtonLabels,
      this->radioButtons);
  this->_placeSmallToggles(
      _area, lo.toggleSets.size(), this->toggleSetLabels, this->toggleSets);
  for (size_t i = 0; i < lo.radioButtons.size(); i++) {
    if (!lo.radioButtons[i].isActive) {
      this->radioButtonLabels[i]->setColour(
          juce::Label::ColourIds::textColourId, juce::Colours::grey);
    } else {
      this->radioButtonLabels[i]->setColour(
          juce::Label::ColourIds::textColourId,
          juce::Colour(lo.spec.foregroundColour));
    }
  }
  for (size_t i = 0; i < lo.toggleSets.size(); i++) {
    if (!lo.toggleSets[i].isActive) {
      this->toggleSetLabels[i]->setColour(
          juce::Label::ColourIds::textColourId, juce::Colours::grey);
    } else {
      this->toggleSetLabels[i]->setColour(juce::Label::ColourIds::textColourId,
          juce::Colour(lo.spec.foregroundColour));
    }
  }
}

template <typename T>
void Editor::_placeSmallToggles(juce::Rectangle<int>& area,
    size_t size,
    std::vector<std::unique_ptr<juce::Label>>& labels,
    std::vector<std::unique_ptr<T>>& _toggles) {
  for (size_t i = 0; i < size; i++) {
    labels[i]->setFont(
        juce::FontOptions(lo.spec.defaultFontSize * this->uiScale));
    area.removeFromTop(int(this->_pad));
    labels[i]->setBounds(
        area.removeFromTop(int(lo.spec.labelHeight * this->uiScale)));

    _toggles[i]->uiScale = this->uiScale;
    _toggles[i]->updateUi();
    _toggles[i]->setBounds(
        area.removeFromTop(int(float(_toggles[i]->toggles.size())
            * lo.spec.radioButtonHeight * this->uiScale)));
  }
}

void Editor::_placeBottomRow(juce::Rectangle<int>& area) {
  auto bottomRowArea =
      area.removeFromBottom(int(lo.spec.toggleHeight * this->uiScale));
  this->borderedAreas.push_back(bottomRowArea);
  auto nToggles = int(lo.toggles.size());
  auto nDropdowns = int(lo.dropdowns.size());
  auto nElements = nToggles + nDropdowns;
  auto columnWidth = bottomRowArea.getWidth() / nElements;
  this->_placeDropdowns(bottomRowArea, columnWidth);
  this->_placeToggles(bottomRowArea, columnWidth);
}

void Editor::_placeDropdowns(juce::Rectangle<int>& area, int columnWidth) {
  for (size_t i = 0; i < lo.dropdowns.size(); i++) {
    auto dropdownArea = area.removeFromLeft(columnWidth);
    auto labelArea = juce::Rectangle<int>();
    if (!lo.dropdowns[i].hideName) {
      labelArea = dropdownArea.removeFromLeft(columnWidth / 2);
      labelArea.reduce(int(this->_pad), int(this->_pad));
      this->dropDownLabels[i]->setBounds(labelArea);
      this->dropDownLabels[i]->setFont(
          juce::FontOptions(lo.spec.defaultFontSize * 0.8f * this->uiScale));
    }
    dropdownArea.reduce(int(this->_pad), int(this->_pad));
    this->dropDowns[i]->setBounds(dropdownArea);
    this->dropDowns[i]->setColour(juce::ComboBox::ColourIds::textColourId,
        juce::Colour(lo.spec.foregroundColour));
    this->dropDowns[i]->setColour(juce::ComboBox::ColourIds::arrowColourId,
        juce::Colour(lo.spec.foregroundColour));
    this->dropDowns[i]->setColour(juce::ComboBox::ColourIds::backgroundColourId,
        juce::Colour(lo.spec.backgroundColour));
    this->dropDowns[i]->setEnabled(lo.dropdowns[i].isActive);
  }
}

void Editor::_placeToggles(juce::Rectangle<int>& area, int columnWidth) {
  for (size_t i = 0; i < lo.toggles.size(); i++) {
    auto toggleArea = area.removeFromLeft(columnWidth);
    toggleArea.reduce(int(this->_pad), int(this->_pad));
    this->toggles[i]->setBounds(toggleArea);
    this->toggles[i]->fontSize = lo.spec.defaultFontSize * this->uiScale;
    this->toggles[i]->colour = lo.spec.foregroundColour;
    this->toggles[i]->setEnabled(lo.toggles[i].isActive);
  }
}

void Editor::_placeSecondaryKnobs(juce::Rectangle<int>& area) {
  auto secondaryKnobsArea =
      area.removeFromBottom(int(lo.spec.secondaryKnobHeight * this->uiScale));
  this->borderedAreas.push_back(secondaryKnobsArea);
  secondaryKnobsArea.reduce(int(this->_pad), int(this->_pad));
  for (size_t i = 0; i < lo.secondaryKnobs.size(); i++) {
    auto knobArea = secondaryKnobsArea.removeFromLeft(
        int(lo.spec.secondaryKnobWidth * this->uiScale));
    auto labelArea =
        knobArea.removeFromTop(int(lo.spec.labelHeight * this->uiScale));
    this->secondaryKnobLabels[i]->setBounds(labelArea);
    this->secondaryKnobs[i]->setBounds(knobArea);
    this->secondaryKnobLabels[i]->setFont(
        juce::FontOptions(lo.spec.defaultFontSize * this->uiScale));
    this->secondaryKnobs[i]->setTextBoxStyle(juce::Slider::TextBoxBelow,
        false,
        int(80.0f * this->uiScale),
        int(lo.spec.labelHeight * this->uiScale));
    this->secondaryKnobs[i]->setEnabled(lo.secondaryKnobs[i].isActive);
  }
}

void Editor::_placeKnobGroups(juce::Rectangle<int>& area) {
  float nColsTotal = 0;
  for (auto& g : lo.knobGroups) {
    if (g.primaryKnobs.size() <= lo.spec.nGroupRows) {
      nColsTotal += 1;
    } else {
      nColsTotal += 2;
    }
  }
  float colWidth = float(area.getWidth()) / nColsTotal;
  for (size_t i = 0; i < lo.knobGroups.size(); i++) {
    auto& g = lo.knobGroups[i];
    auto groupWidth = colWidth;
    if (g.primaryKnobs.size() > lo.spec.nGroupRows) { groupWidth *= 2; }
    auto groupArea = area.removeFromLeft(int(groupWidth));
    this->borderedAreas.push_back(groupArea);
    groupArea.removeFromBottom(int(lo.spec.groupPad * this->uiScale));
    groupArea.removeFromLeft(int(lo.spec.groupPad * this->uiScale));
    groupArea.removeFromRight(int(lo.spec.groupPad * this->uiScale));
    groupArea.removeFromTop(int(lo.spec.groupPad / 2.0f * this->uiScale));
    auto groupLableArea = groupArea.removeFromTop(int(lo.spec.labelHeight));
    this->knobGroupLabels[i]->setBounds(groupLableArea);
    auto nRhs = g.primaryKnobs.size() / 2;
    auto nLhs = nRhs + g.primaryKnobs.size() % 2;
    if (g.primaryKnobs.size() <= lo.spec.nGroupRows) {
      this->_placeGruopKnobColumn(
          groupArea, g.primaryKnobs.size(), i, 1, false);
    } else {
      auto lArea = groupArea.removeFromLeft(groupArea.getWidth() / 2);
      auto pad = int(lo.spec.groupPad / 2.0f * this->uiScale);
      lArea.removeFromRight(pad);
      this->_placeGruopKnobColumn(lArea, nLhs, i, 2, false);
      auto rArea = groupArea;
      rArea.removeFromTop(int(lo.spec.groupEvenColOffset * this->uiScale));
      rArea.removeFromLeft(pad);
      this->_placeGruopKnobColumn(rArea, nRhs, i, 2, true);
    }
  }
}

void Editor::_placeGruopKnobColumn(juce::Rectangle<int>& colArea,
    size_t n,
    size_t i,
    size_t nCols,
    bool even) {
  for (size_t j = 0; j < n; j++) {
    colArea.removeFromTop(int(lo.spec.groupPad * this->uiScale));
    auto kArea =
        colArea.removeFromTop(int(lo.spec.groupKnobHeight * this->uiScale));
    auto labelArea =
        kArea.removeFromTop(int(lo.spec.labelHeight * this->uiScale));
    if (!this->groupKnobLabels[i][j * nCols + even]) { continue; }
    this->groupKnobLabels[i][j * nCols + even]->setBounds(labelArea);
    this->knobGroups[i][j * nCols + even]->setBounds(kArea);
    this->groupKnobLabels[i][j * nCols + even]->setFont(
        juce::FontOptions(lo.spec.defaultFontSize * this->uiScale));
    this->knobGroups[i][j * nCols + even]->setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        colArea.getWidth(),
        int(lo.spec.labelHeight * this->uiScale));
    this->knobGroups[i][j * nCols + even]->setEnabled(
        lo.knobGroups[i].primaryKnobs[j * nCols + even].isActive);
  }
}

void Editor::_placePrimaryKnobs(juce::Rectangle<int>& area) {
  auto pad = int(10.0f * this->uiScale);
  auto nKnobs = lo.primaryKnobs.size();
  size_t nColumns { 0 };
  size_t nRows { 0 };
  this->_calcSliderRowsCols(nKnobs,
      nRows,
      nColumns,
      size_t(lo.spec.maxRows),
      size_t(lo.spec.maxColumns));
  auto knobsArea = area;
  this->borderedAreas.push_back(knobsArea);
  size_t iKnob = 0;
  auto columnWidth = knobsArea.getWidth() / int(nColumns);
  auto rowHeight = knobsArea.getHeight() / int(nRows);
  auto knobHeight =
      int(lo.spec.knobWidth * lo.spec.knobHeightRatio * this->uiScale);
  if (rowHeight > knobHeight) { rowHeight = knobHeight; }
  for (size_t i = 0; i < nRows; i++) {
    auto rowArea = knobsArea.removeFromTop(rowHeight);
    rowArea.removeFromTop(pad);
    rowArea.removeFromBottom(pad);
    for (size_t j = 0; j < nColumns; j++) {
      if (iKnob >= nKnobs) { break; }
      auto knobArea = rowArea.removeFromLeft(columnWidth);
      auto labelArea =
          knobArea.removeFromTop(int(lo.spec.labelHeight * this->uiScale));
      knobArea.removeFromLeft(int(float(this->_pad) * this->uiScale));
      knobArea.removeFromRight(int(float(this->_pad) * this->uiScale));
      this->primaryKnobLabels[iKnob]->setBounds(labelArea);
      this->primaryKnobs[iKnob]->setBounds(knobArea);
      this->primaryKnobs[iKnob]->setEnabled(lo.primaryKnobs[iKnob].isActive);
      iKnob++;
    }
  }
  for (auto& k : this->primaryKnobs) {
    k->setTextBoxStyle(juce::Slider::TextBoxBelow,
        false,
        int(lo.spec.knobWidth * this->uiScale),
        int(lo.spec.labelHeight * this->uiScale));
  }
  for (auto& l : this->primaryKnobLabels) {
    l->setFont(juce::FontOptions(lo.spec.defaultFontSize * this->uiScale));
  }
}

void Editor::_updateColours() {
  this->knobLookAndFeel.backgroundColour = lo.spec.backgroundColour;
  this->knobLookAndFeel.foregroundColour = lo.spec.foregroundColour;
  this->knobLookAndFeel.setColour(
      juce::Slider::ColourIds::textBoxBackgroundColourId,
      juce::Colour(lo.spec.backgroundColour));
  this->knobLookAndFeel.setColour(juce::Slider::ColourIds::textBoxTextColourId,
      juce::Colour(lo.spec.foregroundColour));
  this->getLookAndFeel().setColour(juce::Slider::ColourIds::textBoxTextColourId,
      juce::Colour(lo.spec.foregroundColour));
  this->getLookAndFeel().setColour(
      juce::Slider::ColourIds::textBoxBackgroundColourId,
      juce::Colour(lo.spec.backgroundColour));
  this->getLookAndFeel().setColour(juce::Label::ColourIds::textColourId,
      juce::Colour(lo.spec.foregroundColour));
  this->knobLookAndFeel.setColour(juce::ComboBox::ColourIds::backgroundColourId,
      juce::Colour(lo.spec.backgroundColour));
  this->knobLookAndFeel.setColour(juce::ComboBox::ColourIds::textColourId,
      juce::Colour(lo.spec.foregroundColour));
  for (auto& knob : this->primaryKnobs) { knob->lookAndFeelChanged(); }
  for (auto& knob : this->secondaryKnobs) { knob->lookAndFeelChanged(); }
  for (auto& g : this->knobGroups) {
    for (auto& knob : g) { knob->lookAndFeelChanged(); }
  }
}

void Editor::timerCallback() {
  for (size_t i = 0; i < this->meters.meters.size(); i++) {
    this->meters.refresh(
        i, this->proc.plug.getAndResetPeakLevel(i) /*, lo.getRms(i)*/);
  }
  if (this->proc.plug.uiNeedsUpdate) {
    this->_updateUi();
    this->proc.plug.uiNeedsUpdate = false;
  }
}

void Editor::sliderValueChanged(juce::Slider* p_slider) {
  auto name = p_slider->getName().toStdString();
  auto* p_val = this->proc.plug.getKnobValuePtr(name);
  *p_val = signal_t(p_slider->getValue());
  if (!p_val) {
    DBG(NTFX_PLUGIN_NAME + ": Knob name in UI not found in plugin knobs: '"
        + name + '.');
    return;
  }
  this->proc.plug.update();
  this->_conformUiSilderValues();
}

void Editor::_conformUiSilderValues() {
  // TODO: conform dropdowns, toggles, radiobuttons.
  // TODO: DRY
  bool updateNeeded { false };
  for (size_t i = 0; i < this->primaryKnobs.size(); i++) {
    if (lo.primaryKnobs[i].name == "") { continue; }
    auto juceSliderVal = this->primaryKnobs[i]->getValue();
    auto ntKnobVal = *lo.primaryKnobs[i].p_val;
    if (gcem::abs(ntKnobVal - juceSliderVal) > 1e-6) {
      this->primaryKnobs[i]->setValue(ntKnobVal, juce::dontSendNotification);
      updateNeeded = true;
    }
  }
  for (size_t i = 0; i < this->secondaryKnobs.size(); i++) {
    auto juceSliderVal = this->secondaryKnobs[i]->getValue();
    auto ntKnobVal = *lo.secondaryKnobs[i].p_val;
    if (gcem::abs(ntKnobVal - juceSliderVal) > 1e-6) {
      this->secondaryKnobs[i]->setValue(ntKnobVal, juce::dontSendNotification);
      updateNeeded = true;
    }
  }
  for (size_t i = 0; i < this->knobGroups.size(); i++) {
    for (size_t j = 0; j < this->knobGroups[i].size(); j++) {
      auto juceSliderVal = this->knobGroups[i][j]->getValue();
      auto ntKnobVal = *lo.knobGroups[i].primaryKnobs[j].p_val;
      if (gcem::abs(ntKnobVal - juceSliderVal) > 1e-6) {
        this->knobGroups[i][j]->setValue(ntKnobVal, juce::dontSendNotification);
        updateNeeded = true;
      }
    }
  }
  if (updateNeeded) { this->proc.plug.update(); }
}

void Editor::buttonClicked(juce::Button* p_button) {
  auto name = p_button->getName().toStdString();
  if (name == "?") {
    _openManualInBrowser();
    return;
  }
  auto* p_val = this->proc.plug.getToggleValuePtr(name);
  if (!p_val) {
    DBG(NTFX_PLUGIN_NAME + ": Toggle name in UI not found in plugin toggles: '"
        + name + "'.");
    return;
  }
  *p_val = p_button->getToggleState();
  this->proc.plug.update();
  this->_conformUiSilderValues();
}

void Editor::changeListenerCallback(juce::ChangeBroadcaster* p_b) {
  for (size_t i = 0; i < lo.radioButtons.size(); i++) {
    auto& r = this->radioButtons[i];
    if (p_b != r.get()) { continue; }
    this->proc.plug.update();
    this->proc.plug.uiNeedsUpdate = true;
    return;
  }
  // TODO: Look at this mess...
  for (size_t i = 0; i < lo.toggleSets.size(); i++) {
    auto& g = this->toggleSets[i];
    if (p_b != g.get()) { continue; }
    for (size_t j = 0; j < lo.toggleSets[i].toggles.size(); j++) {
      auto& t = lo.toggleSets[i].toggles[j];
      if (!t.p_val) {
        DBG(NTFX_PLUGIN_NAME + ": Toggle value in group is null.");
        continue;
      }
      *t.p_val = g->toggles[j]->getToggleState();
    }
    this->proc.plug.update();
    this->proc.plug.uiNeedsUpdate = true;
    this->_conformUiSilderValues();
    return;
  }
  DBG(NTFX_PLUGIN_NAME
      + ": RadioButton name in UI not found in plugin toggles.");
}

void Editor::comboBoxChanged(juce::ComboBox* p_box) {
  if (this->titleBarDropDowns.size() < 3) { return; }
  if (p_box == this->titleBarDropDowns[e_uiScale].get()) {
    this->_updateUiScale();
  }
  if (p_box == this->titleBarDropDowns[e_theme].get()) { this->_updateTheme(); }
  if (p_box == this->titleBarDropDowns[e_oversampling].get()) {
    this->_updateOversampling();
  }
  auto name = p_box->getName().toStdString();
  auto p_val = this->proc.plug.getDropDownValuePtr(name);
  if (!p_val) {
    DBG(NTFX_PLUGIN_NAME + ": Failed to get dropdown value for '" + name
        + "'.");
    return;
  }
  *p_val = p_box->getSelectedId() - 1;
  this->proc.plug.update();
  this->_conformUiSilderValues();
}

void Editor::_updateUiScale() {
  auto p_box = this->titleBarDropDowns[e_uiScale].get();
  this->uiScale = 0.5f + 0.25f * (float(p_box->getSelectedId()) - 1.0f);
  this->setSize(int(float(this->unscaledWindowWidth) * this->uiScale),
      int(float(this->unscaledWindowHeight) * this->uiScale));
}

void Editor::_updateOversampling() {
  auto p_box = this->titleBarDropDowns[e_oversampling].get();
  auto mode = p_box->getSelectedId();
  if (this->proc.src.mode == mode) { return; }
  this->proc.updateOversampling(mode);
}

void Editor::_updateTheme() {
  if (!(lo.spec.backgroundColour == 0xFF000000
          || lo.spec.backgroundColour == 0xFFFFFFFF)
      || !(lo.spec.foregroundColour == 0xFF000000
          || lo.spec.foregroundColour == 0xFFFFFFFF)) {
    return;
  }
  auto p_box = this->titleBarDropDowns[e_theme].get();
  auto val = p_box->getSelectedId();
  switch (val) {
  case 1:
    lo.spec.foregroundColour = 0xFF000000;
    lo.spec.backgroundColour = 0xFFFFFFFF;
    break;
  case 2:
    lo.spec.foregroundColour = 0xFFFFFFFF;
    lo.spec.backgroundColour = 0xFF000000;
    break;
  default:
    break;
  }
  this->_updateColours();
  this->_updateUi();
}

std::unique_ptr<juce::Label> Editor::_makeLabel(const std::string name) {
  auto labelText = name;
  std::replace(labelText.begin(), labelText.end(), '_', ' ');
  auto p_label = std::make_unique<juce::Label>(name);
  p_label->setText(labelText, juce::NotificationType::dontSendNotification);
  p_label->setJustificationType(juce::Justification::centred);
  this->addAndMakeVisible(*p_label);
  return p_label;
}
