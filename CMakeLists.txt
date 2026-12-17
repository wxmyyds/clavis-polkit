cmake_minimum_required(VERSION 3.22)
project(clavis-polkit VERSION 2026.12.17 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)
option(INSTALL_USER_SERVICE "Install an opt-in systemd user unit" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets DBus LinguistTools)
find_package(PolkitQt6-1 REQUIRED)

add_library(clavis-dialog STATIC src/policykitagentgui.cpp src/policykitagentgui.h)
target_include_directories(clavis-dialog PUBLIC src)
target_link_libraries(clavis-dialog PUBLIC Qt6::Widgets)

add_executable(clavis-polkit src/main.cpp src/policykitagent.cpp src/policykitagent.h)
target_compile_definitions(clavis-polkit PRIVATE CLAVIS_VERSION="${PROJECT_VERSION}")
target_link_libraries(clavis-polkit PRIVATE clavis-dialog PolkitQt6-1::Agent PolkitQt6-1::Core)

set(translation_targets clavis-polkit)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(dialog-test tests/dialogtest.cpp)
    target_link_libraries(dialog-test PRIVATE clavis-dialog Qt6::Test)
    list(APPEND translation_targets dialog-test)
    add_test(NAME dialog COMMAND dialog-test)
    set_tests_properties(dialog PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
endif()

qt_add_translations(
    TARGETS ${translation_targets}
    SOURCE_TARGETS clavis-dialog clavis-polkit
    TS_FILES translations/clavis-polkit_zh_CN.ts
    RESOURCE_PREFIX /i18n
)

install(TARGETS clavis-polkit RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE AUTHORS DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/clavis-polkit)
if(INSTALL_USER_SERVICE)
    configure_file(data/clavis-polkit.service.in clavis-polkit.service @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/clavis-polkit.service
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/systemd/user)
endif()
