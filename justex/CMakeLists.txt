cmake_minimum_required(VERSION 3.22)

# Minimum macOS. Without this the binaries take the build machine's SDK version as their
# minimum and JUCE's runtime OS checks (@available) are compiled out. Must come before project().
# (FORCE only when empty, so an explicit -DCMAKE_OSX_DEPLOYMENT_TARGET=... still wins.)
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

# Universal binary.
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures for macOS")

# The one place the version lives. Release builds pass -DJUSTEX_VERSION=x.y.z (from the
# justex-vx.y.z tag); it ends up in the About panel, the bundles and the installers.
set(JUSTEX_VERSION "1.0.1" CACHE STRING "Justex version (major.minor.patch)")
project(Justex VERSION ${JUSTEX_VERSION})

# The copyright year is the year it was built, so it never goes stale.
string(TIMESTAMP COPYRIGHT_YEAR "%Y")
add_compile_definitions(COPYRIGHT_YEAR="${COPYRIGHT_YEAR}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

# Windows: link the C++ runtime statically, so nobody needs a Visual C++ redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Build timestamp for the About panel (passed from CI; absent in local builds).
if(BUILD_TIMESTAMP)
    add_compile_definitions(BUILD_TIMESTAMP="${BUILD_TIMESTAMP}")
endif()

# Plug-in formats. There is no standalone app: JUCE's stock window and settings dialog would come with it.
set(JUSTEX_FORMATS "AU;VST3" CACHE STRING "Plugin formats to build")
option(JUSTEX_TESTS "Build the offline tests" OFF)
option(JUSTEX_TOOLS "Build the tools (fr2_run, justex_snapshot)" OFF)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../SDK/JUCE ${CMAKE_CURRENT_BINARY_DIR}/SDK/JUCE)

# AAX for Pro Tools: -DSAMMYJ_AAX=ON (and -DAAX_SDK_PATH=<folder> for Avid's SDK instead of JUCE's).
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/AAX.cmake)
sammyj_enable_aax(JUSTEX_FORMATS)

# The manufacturer/plug-in codes and bundle ID must never change: hosts use them
# to find existing instances in saved sessions.
juce_add_plugin(Justex
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "Sammy J"
    COMPANY_COPYRIGHT "Copyright ${COPYRIGHT_YEAR} Samuel Justice and Ben Minto"
    COMPANY_WEBSITE "https://sweetjusticesound.com"
    COMPANY_EMAIL "sam@samueljustice.net"
    BUNDLE_ID "com.samueljustice.justex"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE SJus
    PLUGIN_CODE Jstx
    FORMATS ${JUSTEX_FORMATS}
    PRODUCT_NAME "Justex"
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    # Where Pro Tools lists it in its plug-in menus (without this it goes under "Other").
    AAX_CATEGORY AAX_ePlugInCategory_Dynamics
    # The two channels share one limiter: a stereo track gets one instance, not two mono ones.
    DISABLE_AAX_MULTI_MONO TRUE
)

if(APPLE)
    set_target_properties(Justex PROPERTIES
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM ""
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Developer ID Application"
        XCODE_ATTRIBUTE_HARDENED_RUNTIME_ENABLED YES
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
    )
endif()

target_sources(Justex
    PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    # The update check shared by every Sammy J plug-in (the editor's "new version" box).
    ${CMAKE_CURRENT_SOURCE_DIR}/../common/SammyJUpdateCheck.cpp
)
target_include_directories(Justex PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../common)

target_compile_definitions(Justex
    PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    _USE_MATH_DEFINES=1
)

# The panel: rendered pictures, where each control sits (manifest.json), the About card, and two typefaces.
juce_add_binary_data(JustexData
    SOURCES
    Resources/Fonts/IBMPlexSansCondensed-SemiBold.ttf
    Resources/Fonts/ArchivoBlack-Regular.ttf
    Resources/Panel/panel_bg.png
    Resources/Panel/states.png
    Resources/Panel/knob_small.png
    Resources/Panel/knob_cog.png
    Resources/Panel/level_outer.png
    Resources/Panel/level_inner.png
    Resources/Panel/manifest.json
    Resources/Panel/about_bg.png
    Resources/Panel/about_states.png
    Resources/Panel/about.json
)

target_link_libraries(Justex
    PRIVATE
    JustexData
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
)

# Links the plug-in's shared code library (the Justex target, which the format wrappers link too), so the
# tests and tools use exactly the code that ships. That library links the JUCE modules privately, so their
# headers are added here by hand; the module sources are not compiled a second time.
function(justex_link_shared_code target)
    target_include_directories(${target} PRIVATE
        Source
        "$<TARGET_PROPERTY:Justex,JUCE_GENERATED_SOURCES_DIRECTORY>"
        "$<TARGET_PROPERTY:juce::juce_core,INTERFACE_INCLUDE_DIRECTORIES>"
        "$<TARGET_PROPERTY:JustexData,INTERFACE_INCLUDE_DIRECTORIES>"
        ${CMAKE_CURRENT_SOURCE_DIR}/../common)
    # The shared code target exports only the JucePlugin_* values; the per-format switches stay private to it.
    target_compile_definitions(${target} PRIVATE
        JucePlugin_Build_VST=0 JucePlugin_Build_VST3=0 JucePlugin_Build_AU=0 JucePlugin_Build_AUv3=0
        JucePlugin_Build_AAX=0 JucePlugin_Build_Standalone=0 JucePlugin_Build_Unity=0 JucePlugin_Build_LV2=0)
    add_dependencies(${target} Justex)
    target_link_libraries(${target} PRIVATE Justex JustexData juce::juce_recommended_config_flags)
endfunction()

# Offline tests (Tests/JustexTests.cpp): the processor at several rates and block sizes, the presets, the
# saved state, and the editor built off screen. Nothing opens a window. Run with ctest.
if(JUSTEX_TESTS)
    enable_testing()
    add_executable(JustexTests Tests/JustexTests.cpp)
    justex_link_shared_code(JustexTests)
    add_test(NAME JustexTests COMMAND JustexTests)
endif()

# Tools: the engine on its own from the command line (fr2_run), and a picture of the panel (justex_snapshot).
if(JUSTEX_TOOLS)
    add_executable(fr2_run tools/fr2_run.cpp)
    add_executable(justex_snapshot tools/snapshot.cpp)
    justex_link_shared_code(justex_snapshot)
endif()
