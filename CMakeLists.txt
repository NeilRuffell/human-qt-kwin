cmake_minimum_required(VERSION 3.20)

project(HumanQtKWin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs6)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(KDECMakeSettings)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets DBus)
find_package(KF6CoreAddons REQUIRED)
find_package(KDecoration3 REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6KCMUtils REQUIRED)

add_library(humanqtkwin MODULE
    src/decoration.cpp
    src/boxshadowrenderer.cpp
)

target_link_libraries(humanqtkwin PRIVATE
    Qt6::Core
    Qt6::Gui
    KF6::CoreAddons
    KF6::ConfigCore
    KDecoration3::KDecoration
)

set_target_properties(humanqtkwin PROPERTIES
    OUTPUT_NAME org.humanqt.kwin
)

install(TARGETS humanqtkwin
    DESTINATION ${KDE_INSTALL_PLUGINDIR}/org.kde.kdecoration3
)

add_library(kcm_humanqtkwin MODULE src/config.cpp)

target_link_libraries(kcm_humanqtkwin PRIVATE
    Qt6::Widgets
    Qt6::DBus
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::KCMUtils
)

install(TARGETS kcm_humanqtkwin
    DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_KCM_PLUGIN_DIR}
)
