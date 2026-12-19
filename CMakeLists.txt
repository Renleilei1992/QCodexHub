cmake_minimum_required(VERSION 3.22)
project(QCodexHub VERSION 0.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8 /permissive-)
endif()
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network Concurrent LinguistTools)
qt_standard_project_setup()
include(CTest)
add_library(hubcore STATIC src/profiles.cpp src/profiles.h src/profileconfig.cpp src/profileconfig.h)
target_sources(hubcore PRIVATE src/connection.cpp src/connection.h src/managedconfig.cpp)
target_include_directories(hubcore PUBLIC src)
target_include_directories(hubcore SYSTEM PRIVATE third_party/tomlplusplus)
target_link_libraries(hubcore PUBLIC Qt6::Core)
add_library(hubui STATIC src/hub.cpp src/hub.h src/icons.cpp src/icons.h
    src/language.cpp src/language.h
    src/profiledialog.cpp src/profiledialog.h src/choicebox.h
    src/connectioneditor.cpp src/connectioneditor.h)
target_link_libraries(hubui PUBLIC hubcore Qt6::Widgets Qt6::Network Qt6::Concurrent)
qt_add_translations(hubui
    TS_FILES i18n/qcodexhub_zh_CN.ts
    SOURCES src/main.cpp src/profiles.cpp src/profileconfig.cpp src/connection.cpp src/managedconfig.cpp
            src/platform_win.cpp src/platform_mac.mm
            src/hub.cpp src/hub.h src/profiledialog.cpp src/profiledialog.h src/language.cpp
            src/connectioneditor.cpp src/connectioneditor.h
    LUPDATE_OPTIONS -locations none)
qt_add_executable(QCodexHub WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(QCodexHub PRIVATE hubui)
target_compile_definitions(QCodexHub PRIVATE QCODEXHUB_VERSION="${PROJECT_VERSION}")
get_target_property(qt_library_type Qt6::Core TYPE)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/package-info.txt"
    "${PROJECT_VERSION}\n${Qt6_VERSION}\n${qt_library_type}\n")
if(WIN32)
    target_sources(QCodexHub PRIVATE src/platform_win.cpp src/vault_win.cpp resources/QCodexHub.rc)
    target_include_directories(QCodexHub PRIVATE resources)
    target_link_libraries(QCodexHub PRIVATE wbemuuid ole32 oleaut32 shell32 user32 advapi32)
    target_compile_definitions(QCodexHub PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00)
elseif(APPLE)
    enable_language(OBJCXX)
    set_target_properties(QCodexHub PROPERTIES OBJCXX_STANDARD 17
        MACOSX_BUNDLE_ICON_FILE QCodexHub.icns)
    set_source_files_properties(resources/QCodexHub.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(QCodexHub PRIVATE src/platform_mac.mm src/vault_mac.mm resources/QCodexHub.icns)
    target_compile_options(QCodexHub PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_link_libraries(QCodexHub PRIVATE "-framework AppKit" "-framework Security")
else()
    message(FATAL_ERROR "QCodexHub supports Windows and macOS.")
endif()
set_target_properties(QCodexHub PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.qcodexhub.manager"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
install(TARGETS QCodexHub BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(WIN32 AND Qt6_VERSION VERSION_GREATER_EQUAL 6.7)
    # Pass each windeployqt flag as a distinct argument, including on Qt 6.8.
    qt_generate_deploy_script(TARGET QCodexHub OUTPUT_SCRIPT deploy_script CONTENT "
        qt6_deploy_runtime_dependencies(
            EXECUTABLE \"$<TARGET_FILE:QCodexHub>\"
            GENERATE_QT_CONF NO_TRANSLATIONS NO_COMPILER_RUNTIME
            DEPLOY_TOOL_OPTIONS --no-opengl-sw --no-system-d3d-compiler)
    ")
else()
    qt_generate_deploy_app_script(TARGET QCodexHub OUTPUT_SCRIPT deploy_script
        NO_TRANSLATIONS NO_COMPILER_RUNTIME)
endif()
install(SCRIPT ${deploy_script})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION .)
install(FILES licenses/GPL-3.0-only.txt licenses/LGPL-3.0-only.txt
    licenses/tomlplusplus-MIT.txt DESTINATION licenses)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(core_tests tests/core_tests.cpp)
    target_link_libraries(core_tests PRIVATE hubcore Qt6::Test)
    add_test(NAME core COMMAND core_tests)
    # Only the production executable links the native process controls.
    add_executable(ui_tests tests/ui_tests.cpp)
    target_link_libraries(ui_tests PRIVATE hubui Qt6::Test)
    add_test(NAME ui COMMAND ui_tests -platform offscreen)
    set_tests_properties(ui PROPERTIES TIMEOUT 30)
endif()
