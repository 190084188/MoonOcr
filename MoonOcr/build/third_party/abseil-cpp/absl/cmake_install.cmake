# Install script for directory: D:/CppProjects/MoonOcr/MoonOcr/third_party/abseil-cpp/absl

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "C:/Program Files/MoonOcr")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY OPTIONAL FILES "D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/Debug/abseil_dll.lib")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY OPTIONAL FILES "D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/Release/abseil_dll.lib")
  endif()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE SHARED_LIBRARY FILES "D:/CppProjects/MoonOcr/MoonOcr/build/bin/Debug/abseil_dll.dll")
  elseif(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE SHARED_LIBRARY FILES "D:/CppProjects/MoonOcr/MoonOcr/build/bin/Release/abseil_dll.dll")
  endif()
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for each subdirectory.
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/base/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/algorithm/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/cleanup/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/container/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/debugging/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/flags/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/functional/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/hash/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/memory/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/meta/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/numeric/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/profiling/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/random/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/status/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/strings/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/synchronization/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/time/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/types/cmake_install.cmake")
  include("D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/utility/cmake_install.cmake")

endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "D:/CppProjects/MoonOcr/MoonOcr/build/third_party/abseil-cpp/absl/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
