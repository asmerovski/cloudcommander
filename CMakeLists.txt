cmake_minimum_required(VERSION 3.20)
project(RcloneCommander VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── Optional KF6 ─────────────────────────────────────────────────────────────
find_package(ECM QUIET)
if(ECM_FOUND)
    set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
    find_package(KF6 QUIET COMPONENTS CoreAddons WidgetsAddons IconThemes)
endif()

# ── Qt6 ──────────────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network Concurrent)

# ── Sources ───────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/FileBrowserPanel.cpp
    src/TabbedPanel.cpp
    src/RcloneBackend.cpp
    src/AccountManager.cpp
    src/SyncDialog.cpp
    src/SchedulerDialog.cpp
    src/AccountDialog.cpp
    src/OptionsDialog.cpp
    src/TransferManager.cpp
    src/FileOperations.cpp
    src/BreadcrumbBar.cpp
    src/SearchDialog.cpp
)

set(HEADERS
    src/MainWindow.h
    src/FileBrowserPanel.h
    src/TabbedPanel.h
    src/RcloneBackend.h
    src/AccountManager.h
    src/SyncDialog.h
    src/SchedulerDialog.h
    src/AccountDialog.h
    src/OptionsDialog.h
    src/TransferManager.h
    src/FileOperations.h
    src/BreadcrumbBar.h
    src/SearchDialog.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS}
    res.qrc)

target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
)

if(KF6_FOUND)
    target_link_libraries(${PROJECT_NAME}
        KF6::CoreAddons
        KF6::WidgetsAddons
        KF6::IconThemes
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_KF6)
endif()

# ── Install ───────────────────────────────────────────────────────────────────
include(GNUInstallDirs)

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# .desktop file
configure_file(
    ${CMAKE_SOURCE_DIR}/packaging/rclone-commander.desktop.in
    ${CMAKE_BINARY_DIR}/rclone-commander.desktop
    @ONLY
)
install(FILES ${CMAKE_BINARY_DIR}/rclone-commander.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

# Icons (hicolor theme hierarchy)
foreach(SIZE 16 22 32 48 64 128 256)
    set(ICON_SRC "${CMAKE_SOURCE_DIR}/packaging/icons/${SIZE}x${SIZE}/rclone-commander.png")
    if(EXISTS ${ICON_SRC})
        install(FILES ${ICON_SRC}
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${SIZE}x${SIZE}/apps
        )
    endif()
endforeach()

# SVG icon
set(SVG_ICON "${CMAKE_SOURCE_DIR}/packaging/icons/scalable/rclone-commander.svg")
if(EXISTS ${SVG_ICON})
    install(FILES ${SVG_ICON}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )
endif()

# Man page
set(MAN_PAGE "${CMAKE_SOURCE_DIR}/packaging/rclone-commander.1")
if(EXISTS ${MAN_PAGE})
    install(FILES ${MAN_PAGE}
        DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
        COMPONENT docs
    )
endif()

# AppStream metainfo
set(METAINFO "${CMAKE_SOURCE_DIR}/packaging/io.github.rclonecommander.metainfo.xml")
if(EXISTS ${METAINFO})
    install(FILES ${METAINFO}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo
    )
endif()

# ── CPack — multi-format packaging ───────────────────────────────────────────
set(CPACK_PACKAGE_NAME              "rclone-commander")
set(CPACK_PACKAGE_VERSION           ${PROJECT_VERSION})
set(CPACK_PACKAGE_VERSION_MAJOR     ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR     ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH     ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Dual-panel file manager with rclone cloud backend")
set(CPACK_PACKAGE_DESCRIPTION
    "Rclone Commander is a Total-Commander-style dual-panel file manager.\n"
    "It uses rclone as its backend, giving access to 40+ cloud providers\n"
    "(S3, Google Drive, OneDrive, Dropbox, SFTP, FTP, WebDAV, SMB …)\n"
    "alongside the local filesystem. Features include tabbed panels,\n"
    "file copy/move/rename/delete, directory sync with live progress,\n"
    "a task scheduler, transfer queue, and a dark theme.")
set(CPACK_PACKAGE_CONTACT           "dev@rclonecommander.io")
set(CPACK_PACKAGE_HOMEPAGE_URL      "https://github.com/your-org/rclone-commander")
set(CPACK_PACKAGE_VENDOR            "RcloneCommander Contributors")
set(CPACK_RESOURCE_FILE_LICENSE     "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_STRIP_FILES               TRUE)

# ── DEB ──────────────────────────────────────────────────────────────────────
set(CPACK_DEBIAN_PACKAGE_NAME       "rclone-commander")
set(CPACK_DEBIAN_PACKAGE_SECTION    "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY   "optional")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "rclone (>= 1.50), libqt6widgets6 (>= 6.2), libqt6network6 (>= 6.2), libqt6core6 (>= 6.2)")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-gtk-platformtheme")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS   "kdiff3")
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION
    "${CPACK_PACKAGE_DESCRIPTION_SUMMARY}\n ${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_DEBIAN_COMPRESSION_TYPE   "xz")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS  ON)

# ── RPM ──────────────────────────────────────────────────────────────────────
set(CPACK_RPM_PACKAGE_NAME          "rclone-commander")
set(CPACK_RPM_PACKAGE_GROUP         "Applications/File")
set(CPACK_RPM_PACKAGE_LICENSE       "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_REQUIRES      "rclone >= 1.50, qt6-qtbase >= 6.2")
set(CPACK_RPM_PACKAGE_SUGGESTS      "qt6-qtsvg")
set(CPACK_RPM_PACKAGE_DESCRIPTION   "${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_RPM_PACKAGE_ARCHITECTURE  "x86_64")
set(CPACK_RPM_COMPRESSION_TYPE      "xz")
set(CPACK_RPM_PACKAGE_AUTOREQ       ON)
set(CPACK_RPM_PACKAGE_AUTOPROV      ON)
# Post-install scriptlet: update icon cache and desktop db
set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE
    "${CMAKE_SOURCE_DIR}/packaging/rpm-post-install.sh")
set(CPACK_RPM_POST_UNINSTALL_SCRIPT_FILE
    "${CMAKE_SOURCE_DIR}/packaging/rpm-post-uninstall.sh")

# ── Select generators based on host OS / CI env variable ─────────────────────
if(DEFINED ENV{CPACK_GENERATORS})
    set(CPACK_GENERATOR "$ENV{CPACK_GENERATORS}")
else()
    # Default: build both DEB and RPM; AppImage is handled separately in CI
    set(CPACK_GENERATOR "DEB;RPM")
endif()

include(CPack)
