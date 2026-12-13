cmake_minimum_required(VERSION 3.22)
# set(NTFX_PLUGIN ntCompressor)

if(NOT DEFINED NTFX_PLUGIN)
  message(FATAL_ERROR "Define plugin to build using '-DNTFX_PLUGIN=[plugin name]'.")
endif()
if(NOT DEFINED NTFX_VERSION)
  message(STATUS "NTFX_VERSION not defined. Please define using '-DNTFX_VERSION=[version]'. Setting to 0.1.0.")
  set(NTFX_VERSION 0.1.0)
endif()
if(NOT DEFINED NTFX_COMPANY)
  message(STATUS "NTFX_COMPANY not defined. Please define using '-DNTFX_COMPANY=[company]'. Setting to 'NTfx'.")
  set(NTFX_COMPANY "NTfx")
endif()
set(NTFX_PLUGIN_FILE "\"plugins/${NTFX_PLUGIN}.h\"")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT "${NTFX_PLUGIN}" STREQUAL "${NTFX_PLUGIN_LAST}")
  set(NTFX_PLUGIN_LAST "${NTFX_PLUGIN}" CACHE STRING "Last plugin built." FORCE)
  set(NTFX_PLUGIN_CODE "" CACHE STRING "" FORCE)
endif()

# The top-level CMakeLists.txt file for a project must contain a literal, direct call to the
# `project()` command. `project()` sets up some helpful variables that describe source/binary
# directories, and the current project version. This is a standard CMake command.

project(${NTFX_PLUGIN} VERSION ${NTFX_VERSION})
enable_testing()

# If you've installed JUCE somehow (via a package manager, or directly using the CMake install
# target), you'll need to tell this project that it depends on the installed copy of JUCE. If you've
# included JUCE directly in your source tree (perhaps as a submodule), you'll need to tell CMake to
# include that subdirectory as part of the build.

# find_package(JUCE CONFIG REQUIRED)        # If you've installed JUCE to your system
# or
add_subdirectory(JUCE) # If you've put JUCE in a subdirectory called JUCE
# add_subdirectory(JuceWrapper)
# add_subdirectory(lib)
# add_subdirectory(plugins)

set(NTFX_FORMATS AU VST3 Standalone)

# If you are building a VST2 or AAX plugin, CMake needs to be told where to find these SDKs on your
# system. This setup should be done before calling `juce_add_plugin`.
# juce_set_vst2_sdk_path(...)
# If you want to build AAX plugins, you need to provide this directory.
set(NTFX_AAX_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/aax-sdk-2-9-0")
if(EXISTS ${NTFX_AAX_SDK_DIR})
  juce_set_aax_sdk_path(${NTFX_AAX_SDK_DIR})
  list(APPEND NTFX_FORMATS AAX)
else()
  message(STATUS "No AAX SDK found at '${NTFX_AAX_SDK_DIR}'. Skipping AAX build.")
endif()


# `juce_add_plugin` adds a static library target with the name passed as the first argument
# (NTFX_PLUGIN here). This target is a normal CMake target, but has a lot of extra properties set
# up by default. As well as this shared code static library, this function adds targets for each of
# the formats specified by the FORMATS arguments. This function accepts many optional arguments.
# Check the readme at `docs/CMake API.md` in the JUCE repo for the full list.

# Generates a plugin ID. On some platforms, SHA256 is not available, so we use a random ID.
function(generate_plugin_id OUT)
  string(SHA256 "${PLUGIN_NAME}" _hash)
  if("${_hash}" STREQUAL "")
    message(STATUS "Can't hash plugin name for id. Generating random string.")
    # random_alpha_string(4 _hash)
    string(RANDOM LENGTH 32 _hash)
    string(REGEX REPLACE "[^A-Za-z]" "" _hash "${_hash}")
  endif()
  string(SUBSTRING "${_hash}" 1 3 _rest)
  string(SUBSTRING "${_hash}" 0 1 _first)
  string(TOUPPER "${_first}" _first)
  string(TOLOWER "${_rest}" _rest)
  set(_combined "${_first}${_rest}")
  set(${OUT} "${_combined}" CACHE STRING "Unique plugin ID." FORCE)
  message(STATUS "Generated new plugin id: ${${OUT}}")
endfunction()


if(DEFINED NTFX_ID)
  set(NTFX_PLUGIN_CODE ${NTFX_ID})
elseif(NOT DEFINED NTFX_PLUGIN_CODE OR "${NTFX_PLUGIN_CODE}" STREQUAL "")
  generate_plugin_id(NTFX_PLUGIN_CODE)
endif()

message(STATUS "Building with plugin id: ${NTFX_PLUGIN_CODE}")

set(NTFX_DO_INSTALL TRUE)
if(WIN32)
  set(NTFX_DO_INSTALL FALSE)
  message(STATUS "Windows platform. Skipping install.")
endif()

if(NOT DEFINED NTFX_AAX_CATEGORY)
  set(NTFX_AAX_CATEGORY)
endif()
if(NOT DEFINED NTFX_VST3_CATEGORY)
  set(NTFX_VST3_CATEGORY)
endif()

# TODO: Icon
juce_add_plugin(${NTFX_PLUGIN}
  # VERSION ...                               # Set this if the plugin version is different to the project version
  # ICON_BIG ...                              # ICON_* arguments specify a path to an image file to use as an icon for the Standalone
  # ICON_SMALL ...
  COMPANY_NAME ${NTFX_COMPANY} # Specify the name of the plugin's author
  IS_SYNTH FALSE # Is this a synth or an effect?
  NEEDS_MIDI_INPUT FALSE # Does the plugin need midi input?
  NEEDS_MIDI_OUTPUT FALSE # Does the plugin need midi output?
  IS_MIDI_EFFECT FALSE # Is this plugin a MIDI effect?
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE # Does the editor need keyboard focus?
  COPY_PLUGIN_AFTER_BUILD ${NTFX_DO_INSTALL} # Should the plugin be installed to a default location after building?
  PLUGIN_MANUFACTURER_CODE ${NTFX_COMPANY} # A four-character manufacturer id with at least one upper-case character
  PLUGIN_CODE ${NTFX_PLUGIN_CODE} # A unique four-character plugin id with exactly one upper-case character
  # GarageBand 10.3 requires the first letter to be upper-case, and the remaining letters to be lower-case
  FORMATS ${NTFX_FORMATS} # The formats to build. Other valid formats are: AAX Unity VST AU AUv3
  PRODUCT_NAME ${NTFX_PLUGIN} # The name of the final executable, which can differ from the target name
  AU_MAIN_TYPE kAudioUnitType_Effect
  AAX_CATEGORY ${NTFX_AAX_CATEGORY}
  VST3_CATEGORIES ${NTFX_VST3_CATEGORY}
)
# AU_MAIN_TYPE Should be one of: kAudioUnitType_Effect, kAudioUnitType_FormatConverter, kAudioUnitType_Generator,
# kAudioUnitType_MIDIProcessor, kAudioUnitType_Mixer, kAudioUnitType_MusicDevice, kAudioUnitType_MusicEffect,
# kAudioUnitType_OfflineEffect, kAudioUnitType_Output, kAudioUnitType_Panner
# AAX_CATEGORY Should be one or more of: None, EQ, Dynamics, PitchShift, Reverb, Delay, Modulation, Harmonic,
# NoiseReduction, Dither, SoundField, HWGenerators, SWGenerators, WrappedPlugin, Effect, and MIDIEffect.
# You may also add the prefix AAX_ePlugInCategory_. Defaults to MIDIEffect when IS_MIDI_EFFECT is TRUE,
# SWGenerators when IS_SYNTH is TRUE, otherwise None.
# VST3_CATEGORIES Should be one or more, separated by spaces, of the following: Fx, Instrument, Analyzer,
# Delay, Distortion, Drum, Dynamics, EQ, External, Filter, Generator, Mastering, Modulation, Mono, Network,
# NoOfflineProcess, OnlyOfflineProcess, OnlyRT, Pitch Shift, Restoration, Reverb, Sampler, Spatial, Stereo,
# Surround, Synth, Tools, Up-Downmix. Defaults to Instrument Synth if IS_SYNTH is TRUE. Otherwise defaults to Fx.

# AU_MAIN_TYPE kAudioUnitType_Effect
# VST3_CATEGORIES EQ
# AAX_CATEGORY AAX_ePlugInCategory_EQ

# ---- patch for Windows ARM ------------------------------------------------
if(WIN32 AND CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64")
  # The component that the VST3 helper builds is named
  #   <pluginname>_VST3   (e.g. gainExample_VST3)
  set(VST3_COMPONENT_TARGET "${JUCE_PLUGIN_NAME}_VST3")

  # Tell CMake that the component must output a DLL
  set_target_properties(${VST3_COMPONENT_TARGET}
    PROPERTIES
    PREFIX "" # no “lib/” prefix
    SUFFIX ".dll" # Windows uses .dll
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_CURRENT_BINARY_DIR}
    LIBRARY_OUTPUT_DIRECTORY_DEBUG ${CMAKE_CURRENT_BINARY_DIR}
  )

  # Let the VST3 helper know that the correct DLL now exists
  add_dependencies(${JUCE_PLUGIN_NAME}_VST3 ${VST3_COMPONENT_TARGET})
endif()


# `target_sources` adds source files to a target. We pass the target that needs the sources as the
# first argument, then a visibility parameter for the sources which should normally be PRIVATE.
# Finally, we supply a list of source files that will be built into the target. This is a standard
# CMake command.

target_sources(${NTFX_PLUGIN}
  PRIVATE
  PluginEditor.cpp
  PluginProcessor.cpp)

# `target_compile_definitions` adds some preprocessor definitions to our target. In a Projucer
# project, these might be passed in the 'Preprocessor Definitions' field. JUCE modules also make use
# of compile definitions to switch certain features on/off, so if there's a particular feature you
# need that's not on by default, check the module header for the correct flag to set here. These
# definitions will be visible both to your code, and also the JUCE module code, so for new
# definitions, pick unique names that are unlikely to collide! This is a standard CMake command.




if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(NTFX_WEB_BROWSER "JUCE_WEB_BROWSER=1")
else()
  # set(NTFX_WEBKIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/microsoft.web.webview2.1.0.4370.26")
  # if(EXISTS ${NTFX_WEBKIT_DIR})
  # set(NTFX_WEB_BROWSER "JUCE_WEB_BROWSER=1")
  # message(STATUS "Building with integrated web browser.")
  # else()
  set(NTFX_WEB_BROWSER "JUCE_WEB_BROWSER=0")
  message(STATUS "Building without integrated web browser.")
  # endif()
endif()

target_compile_definitions(${NTFX_PLUGIN}
  PUBLIC
  # JUCE_WEB_BROWSER and JUCE_USE_CURL would be on by default, but you might not need them.
  # JUCE_WEB_BROWSER=1 # If you remove this, add `NEEDS_WEB_BROWSER TRUE` to the `juce_add_plugin` call
  ${NTFX_WEB_BROWSER}
  JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
  JUCE_USE_CURL=0 # If you remove this, add `NEEDS_CURL TRUE` to the `juce_add_plugin` call
  JUCE_VST3_CAN_REPLACE_VST2=0
  DONT_SET_USING_JUCE_NAMESPACE=1
  JUCE_DONT_DECLARE_PROJECTINFO=1
  NTFX_PLUGIN=${NTFX_PLUGIN}
  NTFX_PLUGIN_FILE=${NTFX_PLUGIN_FILE})

# If your target needs extra binary assets, you can add them here. The first argument is the name of
# a new static library target that will include all the binary resources. There is an optional
# `NAMESPACE` argument that can specify the namespace of the generated binary data class. Finally,
# the SOURCES argument should be followed by a list of source files that should be built into the
# static library. These source files can be of any kind (wav data, images, fonts, icons etc.).
# Conversion to binary-data will happen when your target is built.

# juce_add_binary_data(AudioPluginData SOURCES ...)

# `target_link_libraries` links libraries and JUCE modules to other libraries or executables. Here,
# we're linking our executable target to the `juce::juce_audio_utils` module. Inter-module
# dependencies are resolved automatically, so `juce_core`, `juce_events` and so on will also be
# linked automatically. If we'd generated a binary data target above, we would need to link to it
# here too. This is a standard CMake command.

target_link_libraries(${NTFX_PLUGIN}
  PRIVATE
  # AudioPluginData           # If we'd created a binary data target, we'd link to it here
  juce::juce_audio_utils
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags
)

target_include_directories(${NTFX_PLUGIN} PRIVATE .. ../lib/gcem/include)

# TODO: Figure out how to make pluginval work on Windows.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
  add_subdirectory(pluginval)
  add_subdirectory(tests)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(VENV_PYTHON "${CMAKE_SOURCE_DIR}/../.venv/Scripts/python")
else()
  set(VENV_PYTHON "${CMAKE_SOURCE_DIR}/../.venv/bin/python")
endif()

# Build a list of only the targets that actually exist
set(EXISTING_FORMAT_TARGETS "")
foreach(FMT VST3 Standalone AAX AU VST2)
  # Check if the target was actually created by juce_add_plugin
  if(TARGET ${NTFX_PLUGIN}_${FMT})
    list(APPEND EXISTING_FORMAT_TARGETS ${NTFX_PLUGIN}_${FMT})
  endif()
endforeach()

# Verify we found something, otherwise the script won't run
if(NOT EXISTING_FORMAT_TARGETS)
  message(FATAL_ERROR "No plugin format targets found for ${NTFX_PLUGIN}")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  add_custom_command(TARGET ${NTFX_PLUGIN} POST_BUILD
    COMMAND ${VENV_PYTHON} -c
    "from ntPlugin import build; build.storeManual('${NTFX_PLUGIN}')"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/..
    VERBATIM)
else()
  add_custom_target(ntfx_store_manual ALL
    COMMAND ${VENV_PYTHON} -c
    "from ntPlugin import build; build.storeManual('${NTFX_PLUGIN}')"
    DEPENDS ${EXISTING_FORMAT_TARGETS}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/..
    VERBATIM
  )
endif()

execute_process(
  COMMAND ${VENV_PYTHON} -c
  "from ntPlugin import build; build.updatePluginHeader(['${NTFX_PLUGIN}'])"
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/..
)
# `juce_generate_juce_header` will create a JuceHeader.h for a given target, which will be generated
# into your build tree. This should be included with `#include "JuceHeader.h"`. The include path for
# this header will be automatically added to the target. The main function of the JuceHeader is to
# include all your JUCE module headers; if you're happy to include module headers directly, you
# probably don't need to call this.

# juce_generate_juce_header(${NTFX_PLUGIN})


# if(JUCE_WEB_BROWSER)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # On Linux, WebKit is external and versioned. We must find it.
  find_package(PkgConfig REQUIRED)

  # Try 4.1 first (Fedora 40+), fallback to 4.0 (older distros)
  pkg_check_modules(WEBCORE webkit2gtk-4.1)
  if(NOT WEBCORE_FOUND)
    pkg_check_modules(WEBCORE webkit2gtk-4.0)
  endif()

  if(WEBCORE_FOUND)
    target_include_directories(${NTFX_PLUGIN} PRIVATE ${WEBCORE_INCLUDE_DIRS})
    target_link_libraries(${NTFX_PLUGIN} PRIVATE ${WEBCORE_LIBRARIES})
    # GTK is a dependency of WebKit, but sometimes needs explicit linking
    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    target_include_directories(${NTFX_PLUGIN} PRIVATE ${GTK3_INCLUDE_DIRS})
    target_link_libraries(${NTFX_PLUGIN} PRIVATE ${GTK3_LIBRARIES})
  else()
    message(FATAL_ERROR "WebKit2GTK not found. Please install webkit2gtk-4.1-devel or webkit2gtk-4.0-devel")
  endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
endif()
# endif()
