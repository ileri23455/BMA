cmake_minimum_required(VERSION 3.22)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
project(BMA VERSION 0.5.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.8
    URL_HASH SHA256=08abd711eb0345972974d589648f5c8829cb478bc513ddb34836664b0b36d152)
FetchContent_MakeAvailable(JUCE)

set(formats Standalone VST3)
if(APPLE)
    list(APPEND formats AU)
endif()

juce_add_plugin(BMA
    COMPANY_NAME "BMA"
    BUNDLE_ID music.bma.instrument
    PLUGIN_MANUFACTURER_CODE BmAu
    PLUGIN_CODE BmA1
    PRODUCT_NAME "BMA"
    ICON_BIG Assets/BMA-AppIcon.png
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    FORMATS ${formats})

if(APPLE)
    set_property(TARGET BMA PROPERTY JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)
endif()

file(GLOB grand_samples CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/Grand/*.ogg")
juce_add_binary_data(BMA_Grand HEADER_NAME GrandAssets.h NAMESPACE GrandAssets SOURCES ${grand_samples})
set_target_properties(BMA_Grand PROPERTIES POSITION_INDEPENDENT_CODE ON)

file(GLOB stage_samples CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/Stage/*.ogg")
juce_add_binary_data(BMA_Stage HEADER_NAME StageAssets.h NAMESPACE StageAssets SOURCES
    Sounds/Stage/StageMap.txt ${stage_samples})
set_target_properties(BMA_Stage PROPERTIES POSITION_INDEPENDENT_CODE ON)

file(GLOB palette_samples CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/Voices/*.ogg")
juce_add_binary_data(BMA_Palette HEADER_NAME PaletteAssets.h NAMESPACE PaletteAssets SOURCES
    Sounds/Voices/PaletteMap.txt ${palette_samples})
set_target_properties(BMA_Palette PROPERTIES POSITION_INDEPENDENT_CODE ON)

file(GLOB bow_samples CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/Bows/*.ogg")
juce_add_binary_data(BMA_Bows HEADER_NAME BowsAssets.h NAMESPACE BowsAssets SOURCES
    Sounds/Bows/BowsMap.txt ${bow_samples})
set_target_properties(BMA_Bows PROPERTIES POSITION_INDEPENDENT_CODE ON)

file(GLOB worship_samples CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/Worship/*.ogg")
juce_add_binary_data(BMA_Worship HEADER_NAME WorshipAssets.h NAMESPACE WorshipAssets SOURCES
    Sounds/Worship/WorshipMap.txt ${worship_samples})
set_target_properties(BMA_Worship PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_binary_data(BMA_Panel HEADER_NAME PanelAssets.h NAMESPACE PanelAssets SOURCES
    Assets/BarlowCondensed-Regular.ttf Assets/BarlowCondensed-SemiBold.ttf Assets/BarlowCondensed-ExtraBoldItalic.ttf)
set_target_properties(BMA_Panel PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(BMA PRIVATE Source/BMA.cpp Source/Editor.cpp)
target_compile_features(BMA PRIVATE cxx_std_17)
target_compile_definitions(BMA PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=0)
target_link_libraries(BMA PRIVATE BMA_Grand BMA_Stage BMA_Palette BMA_Bows BMA_Worship BMA_Panel juce::juce_audio_utils juce::juce_recommended_config_flags)

include(CTest)
if(BUILD_TESTING)
    add_executable(BMA_Smoke Source/Smoke.cpp)
    target_link_libraries(BMA_Smoke PRIVATE BMA juce::juce_audio_utils)
    add_test(NAME BMA_Smoke COMMAND BMA_Smoke)
endif()
