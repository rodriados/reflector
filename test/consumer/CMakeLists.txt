# Reflector: A simple struct reflection framework for C++17.
# @file Consumer tests for the installed package and packed header.
cmake_minimum_required(VERSION 3.24)
project(ReflectorConsumer LANGUAGES CXX)

enable_testing()
find_package(Reflector CONFIG REQUIRED)

add_executable(Installed main.cpp)
target_link_libraries(Installed PRIVATE Reflector::Reflector)
add_test(NAME InstalledPackage COMMAND Installed)

# Keep installed Reflector headers off the packed consumer's include path.
# Otherwise, a missing section of the packed header could go unnoticed.
add_executable(Packed main.cpp)
target_compile_features(Packed PRIVATE cxx_std_17)
target_compile_definitions(Packed PRIVATE USE_PACKED_HEADER REFLECTOR_AVOID_LOOPHOLE)
target_include_directories(Packed PRIVATE "${PACKED_HEADER_DIR}" "${SUPERTUPLE_INCLUDE_DIR}")
add_test(NAME PackedHeader COMMAND Packed)
