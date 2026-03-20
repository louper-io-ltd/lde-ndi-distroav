cmake_minimum_required(VERSION 3.16...3.26)

if(OS_LINUX)
  legacy_check()
endif()

add_library(lde-distroav MODULE)

target_link_libraries(lde-distroav PRIVATE OBS::libobs)

target_link_libraries(lde-distroav PRIVATE OBS::frontend-api)

find_qt(COMPONENTS Widgets Core)
find_package(CURL REQUIRED)
target_link_libraries(lde-distroav PRIVATE Qt::Core Qt::Widgets CURL::libcurl)
#
if(APPLE)
  foreach(
    _qt_target
    IN
    ITEMS Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network WrapOpenGL::WrapOpenGL OpenGL::GL OpenGL::GLU
  )
    if(TARGET ${_qt_target})
      foreach(_qt_prop IN ITEMS INTERFACE_LINK_LIBRARIES INTERFACE_LINK_OPTIONS)
        get_target_property(_qt_prop_value ${_qt_target} ${_qt_prop})
        if(_qt_prop_value)
          set(_qt_prop_cleaned "${_qt_prop_value}")
          string(REPLACE "-framework;AGL;" "" _qt_prop_cleaned "${_qt_prop_cleaned}")
          string(REPLACE ";-framework;AGL" "" _qt_prop_cleaned "${_qt_prop_cleaned}")
          string(REPLACE "-framework;AGL" "" _qt_prop_cleaned "${_qt_prop_cleaned}")
          string(REPLACE "-framework AGL" "" _qt_prop_cleaned "${_qt_prop_cleaned}")
          string(REPLACE "/System/Library/Frameworks/AGL.framework" "" _qt_prop_cleaned "${_qt_prop_cleaned}")
          if(NOT _qt_prop_cleaned STREQUAL _qt_prop_value)
            set_property(TARGET ${_qt_target} PROPERTY ${_qt_prop} "${_qt_prop_cleaned}")
          endif()
        endif()
      endforeach()
    endif()
  endforeach()
endif()
#
target_compile_options(
  lde-distroav PRIVATE $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-quoted-include-in-framework-header
                                -Wno-comma>)
set_target_properties(
  lde-distroav
  PROPERTIES AUTOMOC ON
             AUTOUIC ON
             AUTORCC ON)

# cmake-format: off
# Add your custom source files here Header files are optional and only required for visibility.
# e.g. in Xcode or Visual Studio
# cmake-format: on
target_sources(
  lde-distroav
  PRIVATE
    src/forms/output-settings.cpp
    src/forms/output-settings.h
    src/forms/update.cpp
    src/forms/update.h
    src/obs-support/obs-app.hpp
    src/obs-support/remote-text.cpp
    src/obs-support/remote-text.hpp
    src/config.cpp
    src/config.h
    src/main-output.cpp
    src/main-output.h
    src/ndi-filter.cpp
    src/ndi-finder.h
    src/ndi-finder.cpp
    src/ndi-output.cpp
    src/ndi-source.cpp
    src/plugin-main.cpp
    src/plugin-main.h
    src/plugin-support.c
    src/plugin-support.h
    src/premultiplied-alpha-filter.cpp
    src/preview-output.cpp
    src/preview-output.h
)

target_include_directories(lde-distroav PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib/ndi ${CMAKE_CURRENT_SOURCE_DIR}/src)

set_target_properties_obs(lde-distroav PROPERTIES
  FOLDER plugins/lde-distroav
  PREFIX ""
  OUTPUT_NAME lde-distroav)
