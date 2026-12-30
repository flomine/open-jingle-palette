# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)

project(OpenJinglePalette
    VERSION 1.10.0
    DESCRIPTION "Instant jingle player for radio studios"
    HOMEPAGE_URL "https://github.com/flomine/open-jingle-palette"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OJP_BUILD_TESTS "Build the unit tests" ON)
option(OJP_BUILD_APP "Build the application" ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Network Widgets LinguistTools)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat libavcodec libavutil libswresample)
pkg_check_modules(SOUNDTOUCH REQUIRED IMPORTED_TARGET soundtouch)
option(OJP_WITH_MIDI "Enable MIDI control (needs RtMidi)" ON)
if(OJP_WITH_MIDI)
    pkg_check_modules(RTMIDI IMPORTED_TARGET rtmidi)
    if(NOT RTMIDI_FOUND)
        message(WARNING "RtMidi was not found: MIDI control is disabled.")
    endif()
endif()
find_package(Threads REQUIRED)

qt_standard_project_setup()

# --- miniaudio (public domain / MIT-0), used for audio output only ----------
add_library(ojp_miniaudio STATIC third_party/miniaudio/miniaudio.c)
target_include_directories(ojp_miniaudio PUBLIC third_party/miniaudio)
target_compile_definitions(ojp_miniaudio PUBLIC
    MA_NO_DECODING MA_NO_ENCODING MA_NO_GENERATION MA_NO_RESOURCE_MANAGER MA_NO_NODE_GRAPH MA_NO_ENGINE)
target_link_libraries(ojp_miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX AND NOT APPLE)
    target_link_libraries(ojp_miniaudio PUBLIC m)
endif()
if(APPLE)
    target_link_libraries(ojp_miniaudio PUBLIC "-framework CoreFoundation" "-framework CoreAudio"
        "-framework AudioToolbox")
endif()
set_target_properties(ojp_miniaudio PROPERTIES POSITION_INDEPENDENT_CODE ON)

# --- Core library: audio engine, model and playback logic --------------------
add_library(ojp_core STATIC
    src/audio/Analyzer.cpp
    src/audio/Analyzer.h
    src/audio/PcmCache.cpp
    src/audio/PcmCache.h
    src/audio/Decoder.cpp
    src/audio/Decoder.h
    src/audio/Effects.h
    src/audio/Engine.cpp
    src/audio/Engine.h
    src/audio/Distortion.cpp
    src/audio/EffectPresets.cpp
    src/audio/EffectPresets.h
    src/audio/Distortion.h
    src/audio/Dynamics.cpp
    src/audio/DelayLine.h
    src/audio/Dynamics.h
    src/audio/Width.h
    src/audio/Echo.cpp
    src/audio/Echo.h
    src/audio/Equalizer.cpp
    src/audio/Equalizer.h
    src/audio/Filters.cpp
    src/audio/Filters.h
    src/audio/OutputFeed.cpp
    src/audio/OutputFeed.h
    src/audio/Reverb.cpp
    src/audio/Reverb.h
    src/audio/RepeatedPart.cpp
    src/audio/RepeatedPart.h
    src/audio/SegmentReader.cpp
    src/audio/SegmentReader.h
    src/audio/TimeStretcher.h
    src/audio/VoiceFeeder.cpp
    src/audio/Spectrum.cpp
    src/audio/Spectrum.h
    src/audio/RingBuffer.h
    src/audio/Voice.cpp
    src/audio/Voice.h
    src/model/History.cpp
    src/model/History.h
    src/model/Collect.cpp
    src/model/Collect.h
    src/model/CueCsv.cpp
    src/model/CueCsv.h
    src/model/LegacyImport.cpp
    src/model/LegacyImport.h
    src/model/MidiMap.cpp
    src/model/MidiMap.h
    src/model/Palette.cpp
    src/model/Palette.h
    src/model/Project.cpp
    src/model/Project.h
    src/model/Relink.cpp
    src/model/Relink.h
    src/app/AnalysisQueue.cpp
    src/app/Preloader.cpp
    src/app/ShowCheck.cpp
    src/app/ShowCheck.h
    src/app/Preloader.h
    src/app/Backups.cpp
    src/app/Backups.h
    src/app/DataFolder.cpp
    src/app/DataFolder.h
    src/app/MediaPlayer.cpp
    src/app/MediaPlayer.h
    src/app/EventLog.cpp
    src/app/EventLog.h
    src/app/AnalysisQueue.h
    src/app/Log.cpp
    src/app/Log.h
    src/app/Player.cpp
    src/app/PlayerAnnounce.cpp
    src/app/PlayerCues.cpp
    src/app/PlayerGroups.cpp
    src/app/PlayerOutputs.cpp
    src/app/PlayerTracks.cpp
    src/app/PlayerKeys.h
    src/app/OutputSetup.h
    src/app/Player.h
    src/app/UpdateChecker.cpp
    src/app/UpdateChecker.h
)
target_include_directories(ojp_core PUBLIC src)
target_link_libraries(ojp_core PUBLIC Qt6::Core Qt6::Network PkgConfig::FFMPEG PkgConfig::SOUNDTOUCH ojp_miniaudio Threads::Threads)
target_compile_definitions(ojp_core PUBLIC OJP_VERSION="${PROJECT_VERSION}")
# The music players of Linux are reached through D-Bus.
if(UNIX AND NOT APPLE)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_link_libraries(ojp_core PUBLIC Qt6::DBus)
    target_compile_definitions(ojp_core PRIVATE OJP_HAVE_DBUS)
endif()
if(MSVC)
    target_compile_options(ojp_core PRIVATE /W4)
else()
    target_compile_options(ojp_core PRIVATE -Wall -Wextra)
endif()

# --- Application ---------------------------------------------------------------
if(OJP_BUILD_APP)
# The user interface is a library, shared by the application and the
# documentation screenshot generator.
add_library(ojp_ui STATIC
    src/ui/AboutDialog.cpp
    src/ui/AboutDialog.h
    src/ui/DisplayPanel.cpp
    src/ui/DuckingDialog.cpp
    src/ui/DuckingDialog.h
    src/ui/SoundListDialog.cpp
    src/ui/SoundListDialog.h
    src/ui/DisplayPanel.h
    src/ui/EffectsDialog.cpp
    src/ui/EffectsDialog.h
    src/ui/OutputMenu.cpp
    src/ui/OutputMenu.h
    src/ui/OutputsPage.cpp
    src/ui/OutputsPage.h
    src/ui/OutputsPanel.cpp
    src/ui/OutputsPanel.h
    src/ui/Features.h
    src/ui/FeaturesDialog.cpp
    src/ui/FeaturesDialog.h
    src/ui/CueDialog.cpp
    src/ui/CueExport.cpp
    src/ui/CueExport.h
    src/ui/CueDialog.h
    src/ui/CueScreen.cpp
    src/ui/CueScreen.h
    src/ui/GroupRoleDialog.cpp
    src/ui/GroupRoleDialog.h
    src/ui/JingleButton.cpp
    src/ui/JingleButton.h
    src/ui/MainWindow.cpp
    src/ui/MainWindowAnnounce.cpp
    src/ui/MainWindowButtons.cpp
    src/ui/MainWindowCues.cpp
    src/ui/MainWindowDisplay.cpp
    src/ui/MainWindowGroups.cpp
    src/ui/MainWindowMidi.cpp
    src/ui/MainWindowPalettes.cpp
    src/ui/MainWindowProject.cpp
    src/ui/MainWindowSafety.cpp
    src/ui/MainWindowSettings.cpp
    src/ui/MainWindowSupport.h
    src/ui/MainWindow.h
    src/ui/RelinkDialog.cpp
    src/ui/RelinkDialog.h
    src/ui/SelfTest.cpp
    src/ui/SelfTest.h
    src/ui/Settings.cpp
    src/ui/Settings.h
    src/ui/SettingsDialog.cpp
    src/ui/ShowModeButton.cpp
    src/ui/ShowModeButton.h
    src/ui/SettingsDialog.h
    src/ui/Theme.cpp
    src/ui/Theme.h
    src/ui/WaveformDialog.cpp
    src/ui/WaveformDialog.h
    src/ui/VuMeter.cpp
    src/ui/VuMeter.h
)
qt_add_resources(ojp_ui "resources"
    PREFIX "/"
    FILES
        resources/openjp.svg
        resources/time_signal.wav
)
file(GLOB_RECURSE OJP_TRANSLATABLE_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
qt_add_translations(ojp_ui
    TS_FILES translations/openjp_fr.ts translations/openjp_it.ts translations/openjp_es.ts translations/openjp_de.ts translations/openjp_el.ts translations/openjp_hu.ts translations/openjp_pt_BR.ts
    SOURCES ${OJP_TRANSLATABLE_SOURCES}
    RESOURCE_PREFIX "/i18n"
    LUPDATE_OPTIONS -no-obsolete)
target_link_libraries(ojp_ui PUBLIC ojp_core Qt6::Widgets)
# Keep the documented name of the target that updates the translation files.
add_custom_target(openjp_lupdate DEPENDS ojp_ui_lupdate)
if(RTMIDI_FOUND)
    target_sources(ojp_ui PRIVATE
        src/app/MidiInput.cpp
        src/app/MidiInput.h
        src/ui/MidiDialog.cpp
        src/ui/MidiDialog.h)
    target_link_libraries(ojp_ui PUBLIC PkgConfig::RTMIDI)
    target_compile_definitions(ojp_ui PUBLIC OJP_HAVE_MIDI)
endif()
if(NOT MSVC)
    target_compile_options(ojp_ui PRIVATE -Wall -Wextra)
endif()

qt_add_executable(openjp WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(openjp PRIVATE ojp_ui)
if(WIN32)
    # Icon and version information of openjp.exe.
    configure_file(resources/openjp.rc.in ${CMAKE_CURRENT_BINARY_DIR}/openjp.rc @ONLY)
    target_sources(openjp PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/openjp.rc)
endif()
if(APPLE)
    # The .app bundle: name, identifier, version and icon.
    set(OJP_MAC_ICON ${CMAKE_CURRENT_SOURCE_DIR}/resources/openjp.icns)
    target_sources(openjp PRIVATE ${OJP_MAC_ICON})
    set_source_files_properties(${OJP_MAC_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(openjp PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "Open Jingle Palette"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.flomine.open-jingle-palette"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "openjp.icns"
        MACOSX_BUNDLE_COPYRIGHT "GNU GPL v3 or later")
endif()
if(NOT MSVC)
    target_compile_options(openjp PRIVATE -Wall -Wextra)
endif()

include(GNUInstallDirs)
install(TARGETS openjp
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .)
if(UNIX AND NOT APPLE)
    install(FILES packaging/io.github.flomine.open-jingle-palette.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES resources/openjp.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME io.github.flomine.open-jingle-palette.svg)
    install(FILES packaging/io.github.flomine.open-jingle-palette.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
endif()

endif()

# --- Documentation screenshots ---------------------------------------------------
option(OJP_BUILD_SCREENSHOTS "Build the generator of the screenshots of the manual" OFF)
if(OJP_BUILD_APP AND OJP_BUILD_SCREENSHOTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(openjp_screenshots tools/screenshots/main.cpp)
    target_link_libraries(openjp_screenshots PRIVATE ojp_ui Qt6::Test)
endif()

# --- Tests -------------------------------------------------------------------
if(OJP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
