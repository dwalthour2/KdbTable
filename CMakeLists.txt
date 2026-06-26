cmake_minimum_required(VERSION 3.18 FATAL_ERROR)

if(NOT DEFINED CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

project(KdbTable LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Boost REQUIRED COMPONENTS filesystem system)
find_package(ZLIB REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZSTD REQUIRED libzstd)
find_package(GTest)

# ── Static library: the kdb on-disk splayed-column reader/writer ──
file(GLOB KDBTABLE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_library(kdbtable STATIC ${KDBTABLE_SRC})
target_include_directories(kdbtable PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${ZSTD_INCLUDE_DIRS})
target_link_libraries(kdbtable PUBLIC
  Boost::filesystem Boost::system ZLIB::ZLIB ${ZSTD_LIBRARIES})
# Inherited warning suppressions for the aggressive memcpy/mmap buffer code
# (false-positive -Wrestrict / -Warray-bounds / -Wstringop-overflow). Step 4
# cleanup should aim to drop these.
target_compile_options(kdbtable PRIVATE -Wno-restrict -Wno-array-bounds -Wno-stringop-overflow)
# kdbtable.cpp uses SSE4.2 crc32 intrinsics (_mm_crc32_u64/_u8).
target_compile_options(kdbtable PRIVATE -msse4.2)

# Install for downstream use (mirrors QuantModels: into omi-output via build.sh)
file(GLOB KDBTABLE_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")
install(FILES ${KDBTABLE_HEADERS} DESTINATION include/KdbTable)
install(TARGETS kdbtable ARCHIVE DESTINATION lib)

# ── Unit tests (GoogleTest; test/main.cpp provides its own main) ──
if(GTest_FOUND)
  set(KDB_GTEST GTest::gtest)
else()
  set(KDB_GTEST gtest)  # bare lib (e.g. linuxbrew), like QuantModels
endif()

add_executable(kdb_unittest test/kdb.cpp test/qinterop.cpp test/main.cpp)
target_link_libraries(kdb_unittest PRIVATE kdbtable ${KDB_GTEST})
enable_testing()
add_test(NAME kdb_unittest COMMAND kdb_unittest)

# ── Tools ──
add_executable(kdbcompress tools/kdbcompress.cpp)
target_link_libraries(kdbcompress PRIVATE kdbtable)

add_executable(kdbtest1 tools/kdbtest1.cpp)
target_link_libraries(kdbtest1 PRIVATE kdbtable)
