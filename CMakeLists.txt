cmake_minimum_required(VERSION 3.27)

# Qt Creator's package-manager helper runs before this file's body and cannot
# see qt-local.env. Disable its MaintenanceTool find_package provider; Qt is
# located explicitly below.
set(QT_CREATOR_SKIP_MAINTENANCE_TOOL_PROVIDER ON CACHE BOOL "" FORCE)

project(GoogleAIViewer VERSION 1.0.8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# --- Local Qt installation from qt-local.env (optional) ---
# qt-local.env lets each user point at their own Qt version directory without
# editing tracked files or setting an environment variable. The config prefix
# is prepended so stale IDE values such as C:/Qt cannot override it.
set(QT_LOCAL_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/qt-local.env")
if(EXISTS "${QT_LOCAL_CONFIG_FILE}")
    file(STRINGS "${QT_LOCAL_CONFIG_FILE}" _qt_config_lines)
    set(_qt_config_root "")
    set(_qt_config_kit "")
    foreach(_line IN LISTS _qt_config_lines)
        if(_line MATCHES "^[ \t]*QT_ROOT[ \t]*=[ \t]*(.*)$")
            set(_qt_config_root "${CMAKE_MATCH_1}")
        elseif(_line MATCHES "^[ \t]*QT_KIT[ \t]*=[ \t]*(.*)$")
            set(_qt_config_kit "${CMAKE_MATCH_2}")
        endif()
    endforeach()
    string(STRIP "${_qt_config_root}" _qt_config_root)
    string(REPLACE "\"" "" _qt_config_root "${_qt_config_root}")
    string(STRIP "${_qt_config_kit}" _qt_config_kit)
    string(REPLACE "\"" "" _qt_config_kit "${_qt_config_kit}")
    if(_qt_config_root)
        file(TO_CMAKE_PATH "${_qt_config_root}" _qt_config_root)
        if(EXISTS "${_qt_config_root}/lib/cmake/Qt6"
           OR EXISTS "${_qt_config_root}/bin/qmake"
           OR EXISTS "${_qt_config_root}/bin/qmake.exe")
            set(_qt_prefix "${_qt_config_root}")
        elseif(_qt_config_kit)
            set(_qt_prefix "${_qt_config_root}/${_qt_config_kit}")
        elseif(WIN32)
            set(_qt_prefix "${_qt_config_root}/msvc2022_64")
        elseif(APPLE)
            if(EXISTS "${_qt_config_root}/macos/bin/qmake")
                set(_qt_prefix "${_qt_config_root}/macos")
            else()
                set(_qt_prefix "${_qt_config_root}/clang_64")
            endif()
        else()
            set(_qt_prefix "${_qt_config_root}/gcc_64")
        endif()
        if(EXISTS "${_qt_prefix}/lib/cmake/Qt6")
            list(PREPEND CMAKE_PREFIX_PATH "${_qt_prefix}")
            list(REMOVE_DUPLICATES CMAKE_PREFIX_PATH)
            set(CMAKE_PREFIX_PATH "${CMAKE_PREFIX_PATH}" CACHE PATH "Qt/CMake search prefix" FORCE)
            message(STATUS "Qt prefix from qt-local.env: ${_qt_prefix}")
        else()
            message(WARNING "qt-local.env Qt prefix not found: ${_qt_prefix}")
        endif()
    endif()
endif()

# Optional Qt feature probes this Widgets app does not use. On Windows they
# only produce "Could NOT find" noise; skip them there.
if(WIN32)
    # These must be cache entries: Qt's config files and qtkeychain probe them
    # from nested scopes, where ordinary directory variables are not reliable.
    set(CMAKE_DISABLE_FIND_PACKAGE_WrapVulkanHeaders ON CACHE BOOL "" FORCE)
    set(CMAKE_DISABLE_FIND_PACKAGE_PkgConfig ON CACHE BOOL "" FORCE)
    # qtkeychain includes FindPkgConfig directly; quiet its "not found" probe.
    set(PkgConfig_FIND_QUIETLY ON CACHE BOOL "" FORCE)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network Sql)

# --- QtKeychain via FetchContent ---
include(FetchContent)
set(BUILD_WITH_QT6 ON CACHE BOOL "" FORCE)
set(BUILD_TEST_APPLICATION OFF CACHE BOOL "" FORCE)
set(BUILD_TRANSLATIONS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    qtkeychain
    GIT_REPOSITORY https://github.com/frankosterfeld/qtkeychain.git
    GIT_TAG        0.15.0   # Must not have 'v'
)
FetchContent_MakeAvailable(qtkeychain)

set(SOURCES
    src/main.cpp
    src/app/Application.cpp
    src/app/Logger.cpp
    src/app/AuthManager.cpp
    src/api/DriveApi.cpp
    src/api/CopilotApi.cpp
    src/api/ConversationModel.cpp
    src/api/LocalCache.cpp
    src/api/conversationsyncmanager.cpp
    src/models/Conversation.cpp
    src/models/Message.cpp
    src/models/FileAttachment.cpp
    src/ui/MainWindow.cpp
    src/ui/ConversationListPane.cpp
    src/ui/PromptListPane.cpp
    src/ui/ResponsePane.cpp
    src/ui/ImageViewerDialog.cpp
)

set(HEADERS
    src/app/Application.h
    src/app/Logger.h
    src/app/AuthManager.h
    src/api/DriveApi.h
    src/api/CopilotApi.h
    src/api/ConversationModel.h
    src/api/LocalCache.h
    src/api/conversationsyncmanager.h
    src/models/Conversation.h
    src/models/Message.h
    src/models/FileAttachment.h
    src/ui/MainWindow.h
    src/ui/ConversationListPane.h
    src/ui/PromptListPane.h
    src/ui/ResponsePane.h
    src/ui/ImageViewerDialog.h
)

qt_add_executable(${PROJECT_NAME}
    MANUAL_FINALIZATION
    ${SOURCES}
    ${HEADERS}
)

qt_add_resources(${PROJECT_NAME} "app_icons"
    PREFIX "/"
    FILES icon_512.png
)

if(WIN32)
    target_sources(${PROJECT_NAME} PRIVATE app.rc)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
elseif(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_ICON_FILE "icon_512.png"
        MACOSX_BUNDLE_BUNDLE_NAME "GoogleAIViewer"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0.0"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.googleai.viewer")
endif()

# Link Qt6 and QtKeychain
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
    qt6keychain
)

# Tell the compiler where to find keychain.h and the generated qkeychain_export.h
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${qtkeychain_SOURCE_DIR}
    ${qtkeychain_SOURCE_DIR}/qtkeychain
    ${qtkeychain_BINARY_DIR}
)

# With the Visual Studio generator the executable and qt6keychain.dll end up in
# different directories. Keep the DLL beside the executable so Qt Creator can
# launch it directly.
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:qt6keychain>
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying qt6keychain next to GoogleAIViewer.exe"
    )
endif()

qt_finalize_executable(${PROJECT_NAME})