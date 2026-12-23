cmake_minimum_required(VERSION 3.16)
project(SpaceTraderCanvas VERSION 4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate the natID SDK.
if(NOT DEFINED NATID_SDK_ROOT OR NATID_SDK_ROOT STREQUAL "")
    if(WIN32)
        file(TO_CMAKE_PATH "$ENV{USERPROFILE}/natID.SDK" _default_sdk)
    else()
        set(_default_sdk "$ENV{HOME}/natID.SDK")
    endif()
    set(NATID_SDK_ROOT "${_default_sdk}" CACHE PATH "Path to natID.SDK")
endif()
get_filename_component(NATID_SDK_ROOT "${NATID_SDK_ROOT}" ABSOLUTE)

foreach(_module Common.cmake natGUI.cmake)
    if(NOT EXISTS "${NATID_SDK_ROOT}/DevEnv/${_module}")
        message(FATAL_ERROR
            "Required natID SDK file is missing: ${NATID_SDK_ROOT}/DevEnv/${_module}\n"
            "Install natID and its other_bin libraries, or set NATID_SDK_ROOT.")
    endif()
endforeach()

if(WIN32)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}" HOME_ROOT)
else()
    set(HOME_ROOT "$ENV{HOME}")
endif()
set(SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
set(SOLUTION_NAME "SpaceTraderCanvas")

set(_project_binary_dir "${CMAKE_BINARY_DIR}")
include("${NATID_SDK_ROOT}/DevEnv/Common.cmake")
set(CMAKE_BINARY_DIR "${_project_binary_dir}")
include("${NATID_SDK_ROOT}/DevEnv/natGUI.cmake")

foreach(_library MU_LIB_DEBUG MU_LIB_RELEASE NATGUI_LIB_DEBUG NATGUI_LIB_RELEASE)
    if(NOT DEFINED ${_library} OR NOT EXISTS "${${_library}}")
        message(FATAL_ERROR
            "Missing natID binary ${_library}: '${${_library}}'.\n"
            "Install the matching other_bin release for your OS and CPU.")
    endif()
endforeach()

add_library(SpaceTraderCore STATIC
    src/core/Colors.h
    src/core/GameConfig.h
    src/core/PortCatalog.h
    src/core/World.h
    src/core/World.cpp
    src/core/Traffic.cpp
    src/core/Economy.cpp
    src/core/Persistence.cpp
    src/core/FuelAndRepair.h
    src/core/FuelAndRepair.cpp
    src/core/BlackjackGame.h
    src/core/BlackjackGame.cpp
)
target_include_directories(SpaceTraderCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(SpaceTraderCanvas
    src/main.cpp
    src/ui/Scene.h
    src/ui/Scene.cpp
    src/ui/VisibilityOptions.h
    src/ui/PauseMenu.h
    src/ui/PauseMenu.cpp
    src/ui/CasinoView.h
    src/ui/CasinoView.cpp
    src/ui/Panels.cpp
    src/ui/Controller.h
    src/ui/Controller.cpp
    src/ui/SpaceCanvas.h
    src/ui/SpaceCanvas.cpp
    src/ui/SpaceWindow.h
    res/DevRes.xml
    res/main.xml
    res/constellationNames.txt
    res/natural_planet_satellites.txt
    res/official_planet_names.txt
    res/official_star_names.txt
)
target_include_directories(SpaceTraderCanvas SYSTEM PRIVATE "${NATID_SDK_INC}")
target_link_libraries(SpaceTraderCanvas PRIVATE SpaceTraderCore)


if(UNIX AND NOT APPLE)
    target_link_directories(SpaceTraderCanvas PRIVATE "${NATID_SDK_LIB}")
    foreach(_variant DEBUG RELEASE)
        foreach(_lib MU NATGUI)
            get_filename_component(_filename "${${_lib}_LIB_${_variant}}" NAME)
            if(_variant STREQUAL "DEBUG")
                target_link_libraries(SpaceTraderCanvas PRIVATE debug "-l:${_filename}")
            else()
                target_link_libraries(SpaceTraderCanvas PRIVATE optimized "-l:${_filename}")
            endif()
        endforeach()
    endforeach()
else()
    target_link_libraries(SpaceTraderCanvas PRIVATE
        debug "${MU_LIB_DEBUG}"
        debug "${NATGUI_LIB_DEBUG}"
        optimized "${MU_LIB_RELEASE}"
        optimized "${NATGUI_LIB_RELEASE}"
    )
endif()

set_target_properties(SpaceTraderCore PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
set_target_properties(SpaceTraderCanvas PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

setIDEPropertiesForGUIExecutable(SpaceTraderCanvas "${CMAKE_CURRENT_SOURCE_DIR}")
setPlatformDLLPath(SpaceTraderCanvas)

if(APPLE)
    set_target_properties(SpaceTraderCanvas PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "Space Trader Canvas"
        MACOSX_BUNDLE_GUI_IDENTIFIER "ba.spacetrader.canvas"
        XCODE_GENERATE_SCHEME TRUE
        XCODE_SCHEME_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        XCODE_SCHEME_ARGUMENTS "-devResPath=${CMAKE_CURRENT_SOURCE_DIR}"
        BUILD_RPATH "${NATID_SDK_LIB}"
    )
    set_source_files_properties(res/DevRes.xml res/main.xml PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources/res"
    )
elseif(WIN32)
    set_target_properties(SpaceTraderCanvas PROPERTIES
        WIN32_EXECUTABLE TRUE
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        VS_DEBUGGER_COMMAND_ARGUMENTS "-devResPath=${CMAKE_CURRENT_SOURCE_DIR}"
    )
else()
    set_target_properties(SpaceTraderCanvas PROPERTIES
        BUILD_RPATH "$ORIGIN;${NATID_SDK_LIB}"
    )
endif()

add_custom_command(TARGET SpaceTraderCanvas POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/res"
        "$<TARGET_FILE_DIR:SpaceTraderCanvas>/res"
    VERBATIM
)

foreach(_target SpaceTraderCore SpaceTraderCanvas)
    get_target_property(_sources ${_target} SOURCES)
    source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${_sources})
endforeach()
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT SpaceTraderCanvas)

message(STATUS "natID SDK: ${NATID_SDK_ROOT}")
