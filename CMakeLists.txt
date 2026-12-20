# Build of LiveView with OpenSceneGraph 3.6.x, osgEarth 3.8.x, osgART
# (TameShrew_osgART) and ARToolKit 5 (TameShrew_ARToolKit5).
#
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=/opt/osgearth \
#         -DOSGART_ROOT=<osgART install prefix>
#   cmake --build build
#
# osgEarth must be built with -DOSGEARTH_BUILD_LEGACY_CONTROLS_API=ON (as
# build_osgearth.sh does) for the on-screen controls.
cmake_minimum_required(VERSION 3.10)
project(TameShrew CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)
find_package(OpenThreads REQUIRED)
find_package(OpenSceneGraph 3.6 REQUIRED COMPONENTS osgDB osgGA osgText osgUtil osgViewer)
find_package(osgEarth REQUIRED)

# osgART has no CMake package: point OSGART_ROOT at its install prefix
find_path(OSGART_INCLUDE_DIR osgART/Foundation
	HINTS ${OSGART_ROOT} $ENV{OSGART_ROOT} ../TameShrew_osgART PATH_SUFFIXES include)
find_library(OSGART_LIBRARY osgART
	HINTS ${OSGART_ROOT} $ENV{OSGART_ROOT} PATH_SUFFIXES lib)
if(NOT OSGART_INCLUDE_DIR OR NOT OSGART_LIBRARY)
	message(FATAL_ERROR "osgART not found: set OSGART_ROOT")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED libusb-1.0)

add_executable(LiveView
	Datum.cpp
	Garmin.cpp
	LiveView.cpp
	NMEA.cpp
	PlaybackVideo.cpp
	SerialStream.cpp
	SocketStream.cpp
	USBFinder.cpp
	USBStream.cpp
	common.cpp
)

target_include_directories(LiveView PRIVATE
	${OSGART_INCLUDE_DIR}
	${OPENSCENEGRAPH_INCLUDE_DIRS}
	${LIBUSB_INCLUDE_DIRS}
)
target_compile_options(LiveView PRIVATE -Wall -Wno-unused-parameter -Wno-deprecated-declarations)
target_link_libraries(LiveView
	osgEarth::osgEarth
	${OSGART_LIBRARY}
	${OPENSCENEGRAPH_LIBRARIES}
	${OPENTHREADS_LIBRARIES}
	${LIBUSB_LIBRARIES}
	${OPENGL_LIBRARIES}
	pthread
)
install(TARGETS LiveView RUNTIME DESTINATION bin)
