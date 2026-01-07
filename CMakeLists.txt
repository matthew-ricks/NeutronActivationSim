cmake_minimum_required(VERSION 3.10)

project(Nactivation LANGUAGES CXX)

# Geant4 11+ typically requires at least C++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Hardcode Geant4_DIR to avoid accidentally picking up a different Geant4
# when multiple versions are installed on the same machine.
set(Geant4_DIR "/home/mttricks/geant4/geant4-v11.4.0-build" CACHE PATH "Path to directory containing Geant4Config.cmake" FORCE)
find_package(Geant4 REQUIRED)

if(DEFINED Geant4_VERSION)
	message(STATUS "Found Geant4 version: ${Geant4_VERSION}")
endif()
if(DEFINED Geant4_DIR AND NOT "${Geant4_DIR}" STREQUAL "")
	message(STATUS "Using Geant4_DIR: ${Geant4_DIR}")
endif()

# Geant4 provides a helper use-file in most installations.
if(DEFINED Geant4_USE_FILE)
	include(${Geant4_USE_FILE})
endif()

# Add source files
file(GLOB SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cc)

# Create the executable
add_executable(Nactivation ${SOURCES})

target_include_directories(Nactivation PRIVATE
	${PROJECT_SOURCE_DIR}/include
	${Geant4_INCLUDE_DIRS}
)

target_link_libraries(Nactivation PRIVATE ${Geant4_LIBRARIES})


