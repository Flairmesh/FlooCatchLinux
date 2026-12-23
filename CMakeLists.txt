cmake_minimum_required(VERSION 3.21)

project(FlooCatchLinux VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(GNUInstallDirs)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets SerialPort)

qt_standard_project_setup()

qt_add_executable(FlooCatchLinux
    src/main.cpp
    src/MainWindow.cpp
    src/Localization.cpp
    src/SerialSession.cpp
    src/AuracastParser.cpp
    src/AudioBackend.cpp
    assets/FlooCatchLinux.qrc
)

target_include_directories(FlooCatchLinux PRIVATE src)
target_compile_definitions(FlooCatchLinux PRIVATE
    FLOOCATCH_VERSION="${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
)

target_link_libraries(FlooCatchLinux PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::SerialPort
)

install(TARGETS FlooCatchLinux RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES assets/flairmesh-floocatch.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES assets/AppIcon.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps
    RENAME flairmesh-floocatch.png
)
install(FILES README.md LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/FlooCatchLinux
)

set(CPACK_PACKAGE_NAME "FlooCatchLinux")
set(CPACK_PACKAGE_VENDOR "Flairmesh Technologies")
set(CPACK_PACKAGE_CONTACT "support@flairmesh.com")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Linux receiver app for the FlooGoo FMA120 Auracast receiver")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://www.flairmesh.com/Dongle/FMA120.html#receiver")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
set(CPACK_PACKAGE_FILE_NAME "FlooCatchLinux-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

set(CPACK_GENERATOR "DEB;RPM")

set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION sound)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "pipewire-bin, wireplumber")

set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Applications/Multimedia")
set(CPACK_RPM_PACKAGE_URL "${CPACK_PACKAGE_HOMEPAGE_URL}")
set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase-gui, qt6-qtserialport, pipewire-utils, wireplumber")
set(CPACK_RPM_PACKAGE_AUTOREQPROV ON)

include(CPack)
