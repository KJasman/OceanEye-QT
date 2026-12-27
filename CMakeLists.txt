cmake_minimum_required(VERSION 3.16...3.31)

project(OceanEye VERSION 0.2 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

set(COMPONENT_NAME_MAIN OceanEye)

# Install into the build tree unless the caller chose a prefix.
if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install prefix" FORCE)
endif ()

option(OCEANEYE_BUILD_TESTS "Build the OceanEye Qt Test suite" ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets Concurrent Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Concurrent Test)

# ---------------------------------------------------------------------------
# OpenCV
# ---------------------------------------------------------------------------
# Only link the OpenCV modules the app uses (linking all of them pulls in
# optional modules such as viz, which drags in VTK).
set(OCEANEYE_OPENCV_MODULES core imgproc imgcodecs videoio dnn)

if (WIN32)
    # Point this at your OpenCV build (or set OpenCV_DIR / add it to PATH).
    set(OCEANEYE_OPENCV_ROOT "C:/opencv/build" CACHE PATH "Where to look for OpenCV on Windows")
    find_package(OpenCV REQUIRED COMPONENTS ${OCEANEYE_OPENCV_MODULES} PATHS "${OCEANEYE_OPENCV_ROOT}")
else ()
    find_package(OpenCV REQUIRED COMPONENTS ${OCEANEYE_OPENCV_MODULES})
endif ()

# Report whether this OpenCV build can run DNN inference on CUDA.
if (OpenCV_CUDA_VERSION)
    message(STATUS "OpenCV ${OpenCV_VERSION} built with CUDA ${OpenCV_CUDA_VERSION}")
else ()
    message(STATUS "OpenCV ${OpenCV_VERSION} built without CUDA: inference runs on the CPU")
endif ()

# ---------------------------------------------------------------------------
# Vendored dependencies (git submodules)
# ---------------------------------------------------------------------------
foreach (_submodule yaml-cpp QtAwesome)
    if (NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_submodule}/CMakeLists.txt")
        message(FATAL_ERROR "Submodule '${_submodule}' is missing. Run: git submodule update --init --recursive")
    endif ()
endforeach ()

set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
set(YAML_CPP_FORMAT_SOURCE OFF CACHE BOOL "" FORCE)
add_subdirectory(yaml-cpp EXCLUDE_FROM_ALL)
add_subdirectory(QtAwesome EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# oceaneye_core: everything except main(), shared by the app and the tests
# ---------------------------------------------------------------------------
add_library(oceaneye_core STATIC
    src/core/mainwindow.cpp src/core/mainwindow.h src/core/mainwindow.ui
    src/core/exportdialog.cpp src/core/exportdialog.h src/core/exportdialog.ui
    src/core/editmediadialog.h src/core/editmediadialog.cpp src/core/editmedia.ui
    src/core/welcomewindow.cpp src/core/welcomewindow.h src/core/welcomewindow.ui
    src/core/detectoptions.h src/core/detectoptions.cpp src/core/detectoptions.ui

    src/gui/annotatedimage.cpp src/gui/annotatedimage.h
    src/gui/flowlayout.cpp src/gui/flowlayout.h
    src/gui/waitingdialog.cpp src/gui/waitingdialog.h

    src/util/yolov8.cpp src/util/yolov8.h
    src/util/project.cpp src/util/project.h
    src/util/videoslicer.cpp src/util/videoslicer.h

    src/gui/settings/settings.h src/gui/settings/settings.cpp
    src/gui/settings/projectsettings.h src/gui/settings/projectsettings.cpp
    src/gui/settings/globalsettings.h src/gui/settings/globalsettings.cpp
    src/util/settings.h src/util/settings.cpp
    src/util/logger.h src/util/logger.cpp
)

target_include_directories(oceaneye_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/util
)
target_include_directories(oceaneye_core SYSTEM PUBLIC ${OpenCV_INCLUDE_DIRS})

target_link_libraries(oceaneye_core PUBLIC
    QtAwesome
    yaml-cpp::yaml-cpp
    ${OpenCV_LIBS}
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Concurrent
)

# Qt resources are compiled into each executable (static libraries would need
# Q_INIT_RESOURCE calls to keep them from being dropped by the linker).
set(OCEANEYE_RESOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/resources/resources.qrc
    ${CMAKE_CURRENT_SOURCE_DIR}/qdarkstyle/dark/darkstyle.qrc
    ${CMAKE_CURRENT_SOURCE_DIR}/qdarkstyle/light/lightstyle.qrc
)

# ---------------------------------------------------------------------------
# OceanEye application
# ---------------------------------------------------------------------------
qt_add_executable(OceanEye
    MANUAL_FINALIZATION
    src/main.cpp
    ${OCEANEYE_RESOURCES}
    packages/com.oceaneye.root/package.xml
    src/resources/licence.txt
    src/resources/about.md
)

target_link_libraries(OceanEye PRIVATE oceaneye_core)

set_target_properties(OceanEye PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER com.oceaneye.OceanEye
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS OceanEye
    BUNDLE DESTINATION . COMPONENT ${COMPONENT_NAME_MAIN}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${COMPONENT_NAME_MAIN}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${COMPONENT_NAME_MAIN}
)

qt_finalize_executable(OceanEye)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if (OCEANEYE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()

# ---------------------------------------------------------------------------
# Platform packaging
# ---------------------------------------------------------------------------
if (WIN32)
    install(FILES $<TARGET_RUNTIME_DLLS:OceanEye> TYPE BIN COMPONENT ${COMPONENT_NAME_MAIN})

    # MinGW runtime DLLs live next to the compiler.
    if (MINGW)
        get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach (_dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
            find_file(_dll_path_${_dll} ${_dll}
                HINTS "${_mingw_bin}" "${_mingw_bin}/../x86_64-w64-mingw32/lib" NO_DEFAULT_PATH)
            if (_dll_path_${_dll})
                install(FILES "${_dll_path_${_dll}}" TYPE BIN COMPONENT ${COMPONENT_NAME_MAIN})
            else ()
                message(WARNING "Could not find ${_dll} near ${CMAKE_CXX_COMPILER}; the installer may not run")
            endif ()
        endforeach ()
    endif ()

    # OpenCV loads its FFmpeg plugin at runtime, so it is not a link dependency.
    file(GLOB_RECURSE _opencv_ffmpeg_dll "${OpenCV_DIR}/../*opencv_videoio_ffmpeg*_64.dll")
    if (_opencv_ffmpeg_dll)
        list(GET _opencv_ffmpeg_dll 0 _opencv_ffmpeg_dll)
        install(FILES "${_opencv_ffmpeg_dll}" TYPE BIN COMPONENT ${COMPONENT_NAME_MAIN})
    else ()
        message(WARNING "opencv_videoio_ffmpeg DLL not found under ${OpenCV_DIR}; video import will not work in the installer")
    endif ()

    set(CPACK_IFW_ROOT "C:/Qt/Tools/QtInstallerFramework/4.8" CACHE PATH "Qt Installer Framework location")

    get_target_property(_qmake_location Qt${QT_VERSION_MAJOR}::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_location}" DIRECTORY)
    find_program(WINDEPLOYQT windeployqt HINTS "${_qt_bin_dir}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/deploy-qt-windows.cmake.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/deploy-qt-windows.cmake" @ONLY)
    set(CPACK_PRE_BUILD_SCRIPTS "${CMAKE_CURRENT_BINARY_DIR}/deploy-qt-windows.cmake")

    set(CPACK_GENERATOR "IFW")
elseif (APPLE)
    install(CODE "
    include(BundleUtilities)
    fixup_bundle(\"\${CMAKE_INSTALL_PREFIX}/OceanEye.app\" \"\" \"${OpenCV_DIR}\")
    " COMPONENT ${COMPONENT_NAME_MAIN})

    set_target_properties(OceanEye PROPERTIES INSTALL_RPATH @executable_path/../Frameworks)

    set(CPACK_GENERATOR "DragNDrop")
else ()
    set(CPACK_GENERATOR "TGZ")
endif ()

# TO CREATE AN INSTALLER RUN THESE COMMANDS IN ORDER (from the build directory):
#   cmake --build . --target all
#   cmake --build . --target install
#   cmake --build . --target package

include(InstallRequiredSystemLibraries)
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_MONOLITHIC_INSTALL TRUE)
set(CPACK_PACKAGE_DIRECTORY dist)
set(CPACK_PACKAGE_INSTALL_DIRECTORY ${PROJECT_NAME})
set(CPACK_PACKAGE_HOMEPAGE_URL https://github.com/OceanEye-Project/OceanEye-QT)
set(CPACK_VERBATIM_VARIABLES TRUE)

set(CPACK_IFW_PACKAGE_NAME "OceanEye")
set(CPACK_IFW_PACKAGE_TITLE "OceanEye")
set(CPACK_IFW_PACKAGE_PUBLISHER "SOLIDS Lab, UVic")
set(CPACK_IFW_PACKAGE_WIZARD_STYLE "Aero")
set(CPACK_IFW_PACKAGE_MAINTENANCE_TOOL_NAME "OceanEye Configuration")
set(CPACK_IFW_PACKAGE_CONTROL_SCRIPT "${CMAKE_SOURCE_DIR}/packages/com.oceaneye.root/installscript.qs")

set(CPACK_IFW_PACKAGE_START_MENU_DIRECTORY "OceanEye")
set(CPACK_IFW_TARGET_DIRECTORY "@ApplicationsDir@/OceanEye")
set(CPACK_IFW_ADMIN_TARGET_DIRECTORY "@ApplicationsDir@/OceanEye")

include(CPack)

if (CPACK_GENERATOR STREQUAL "IFW")
    include(CPackIFW)
endif ()

cpack_add_component(${COMPONENT_NAME_MAIN} REQUIRED)

if (CPACK_GENERATOR STREQUAL "IFW")
    cpack_ifw_configure_component(${COMPONENT_NAME_MAIN} ESSENTIAL FORCED_INSTALLATION)
endif ()
