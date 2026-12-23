cmake_minimum_required(VERSION 3.21)
project(Lou VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.4 REQUIRED COMPONENTS Quick QuickControls2 Multimedia Sql Network Concurrent)
find_package(TagLib 2.0 REQUIRED CONFIG)
set(lou_core src/PlayerController.cpp src/PlayerController.h src/LibraryStore.cpp src/LibraryStore.h src/AudioMetadata.cpp src/AudioMetadata.h src/MediaImporter.cpp src/MediaImporter.h src/DiscordPresence.cpp src/DiscordPresence.h)
qt_add_executable(lou apps/desktop/main.cpp ${lou_core})
target_include_directories(lou PRIVATE src)
target_link_libraries(lou PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Multimedia Qt6::Sql Qt6::Network Qt6::Concurrent TagLib::TagLib)
set(lou_qml
    ui/Main.qml
    ui/components/LouDialog.qml
    ui/components/LouButton.qml
    ui/components/LouField.qml
    ui/components/LouCombo.qml
    ui/components/LouCheck.qml
    ui/components/LouMenuItem.qml
    ui/components/LouIcon.qml
    ui/components/MusicCard.qml
    ui/components/SectionHeading.qml
    ui/components/IconButton.qml
    ui/components/CardShelf.qml
    ui/components/HomePage.qml
    ui/components/PlayerBar.qml
    ui/components/Sidebar.qml
    ui/components/TrackList.qml
    ui/components/LouSlider.qml
)
set(lou_assets
    packaging/lou.png
    ui/assets/edge.png
    ui/assets/lou-emblem.png
    ui/assets/after-dark.png
    ui/assets/favoritas.png
    ui/assets/rap.png
    ui/assets/chill.png
    ui/assets/gaming.png
    ui/assets/mejores.png
    ui/assets/eclipse.png
    ui/assets/obsidian.png
    ui/assets/star.png
    ui/assets/silver.png
    ui/assets/lines.png
    ui/assets/cross.png
)
file(GLOB lou_icons RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS ui/assets/icons/*.svg)
list(APPEND lou_assets ${lou_icons})
qt_add_resources(lou "lou_ui" PREFIX "/" FILES ${lou_qml} ${lou_assets})
set_target_properties(lou PROPERTIES WIN32_EXECUTABLE TRUE MACOSX_BUNDLE TRUE)
include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(lou_test_audio "${CMAKE_CURRENT_BINARY_DIR}/test-fixtures/Prueba Lou.wav")
    add_custom_command(OUTPUT "${lou_test_audio}"
        COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_test_audio.py" "${lou_test_audio}"
        DEPENDS tools/generate_test_audio.py VERBATIM)
    add_custom_target(lou_test_fixtures DEPENDS "${lou_test_audio}")
    qt_add_executable(lou_tests tests/controller_test.cpp ${lou_core})
    add_dependencies(lou_tests lou_test_fixtures)
    target_include_directories(lou_tests PRIVATE src)
    target_compile_definitions(lou_tests PRIVATE LOU_SAMPLE_PATH="${lou_test_audio}")
    target_link_libraries(lou_tests PRIVATE GTest::gtest Qt6::Multimedia Qt6::Sql Qt6::Network Qt6::Concurrent TagLib::TagLib)
    add_test(NAME controller COMMAND lou_tests)
    set_tests_properties(controller PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

include(GNUInstallDirs)
install(TARGETS lou RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} BUNDLE DESTINATION .)
if(UNIX AND NOT APPLE)
    install(FILES packaging/lou.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/lou.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
    install(FILES packaging/lou-512.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps RENAME lou.png)
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "lou-music")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_CONTACT "Lou Music")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Reproductor musical Lou")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6sql6-sqlite, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs, qml6-module-qtquick-templates, qml6-module-qt-labs-folderlistmodel, qml6-module-qtqml, qml6-module-qtqml-models, qml6-module-qtqml-workerscript, qt6-svg-plugins")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "yt-dlp, ffmpeg, nodejs")
    include(CPack)
endif()
