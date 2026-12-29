cmake_minimum_required(VERSION 3.21)
project(freesbee-clock VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)
find_package(Qt6 6.5 QUIET COMPONENTS DBus)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Core clock library
add_library(clock_core STATIC
    src/clock_types.h
    src/clock_utils.h
    src/clock_utils.cpp
    src/clock_state_store.h
    src/clock_state_store.cpp
)
target_include_directories(clock_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(clock_core PUBLIC Qt6::Core)

if(BUILD_TESTING)
    add_executable(test_clock tests/test_clock.cpp)
    target_link_libraries(test_clock PRIVATE clock_core)
    add_test(NAME clock_core COMMAND test_clock)
endif()

# ---------------------------------------------------------------- FreesbeeUI
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-clock
    src/main.cpp
    src/desktop_notifier.h
    src/desktop_notifier.cpp
    src/clock_controller.h
    src/clock_controller.cpp
)

set(CLOCK_QML_FILES
    qml/Main.qml
    qml/ClockView.qml
    qml/WorldClockPage.qml
    qml/AlarmsPage.qml
    qml/StopwatchPage.qml
    qml/TimerPage.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS CLOCK_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

qt_add_qml_module(freesbee-clock
    URI Freesbee.Clock
    VERSION 1.0
    DEPENDENCIES TARGET FreesbeeUI TARGET Mahina
    QML_FILES ${CLOCK_QML_FILES}
    RESOURCES
        assets/icons/freesbee-clock.svg
)

target_include_directories(freesbee-clock PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-clock PRIVATE
    CLOCK_VERSION="${PROJECT_VERSION}"
    CLOCK_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    CLOCK_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-clock/translations"
    FREESBEE_CLOCK_HAS_DBUS=$<BOOL:${Qt6DBus_FOUND}>
)

target_link_libraries(freesbee-clock PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    clock_core
)

if(Qt6DBus_FOUND)
    target_link_libraries(freesbee-clock PRIVATE Qt6::DBus)
endif()

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-clock RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-clock.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-clock.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
