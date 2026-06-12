#
# Dependencies:
#   sudo apt install cmake binutils-dev libunwind-dev uuid-dev \
#                    libssl-dev libcurl4-openssl-dev zlib1g-dev
#                    
# Build:
#
#   DIST=~/workspace/dist
#   mkdir build && cd build
#   cmake -DCMAKE_PREFIX_PATH=$DIST -DCMAKE_INSTALL_PREFIX=$DIST ../
#   make && make install
#
cmake_minimum_required(VERSION 3.16)
project(ion CXX)


# locate dependencies
find_package(PNG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)

find_library(LIBUNWIND unwind REQUIRED)
find_library(LIBUUID uuid REQUIRED)
find_library(LIBBFD bfd REQUIRED)
find_library(LIBDL dl REQUIRED)


# setup build output dirs
set(ION_SRC_DIR ${PROJECT_SOURCE_DIR}/cpp)
set(ION_OUT_DIR ${PROJECT_BINARY_DIR}/dist)

set(ION_BIN_DIR ${ION_OUT_DIR}/bin)
set(ION_LIB_DIR ${ION_OUT_DIR}/lib)
set(ION_INC_DIR ${ION_OUT_DIR}/include/ion)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ION_BIN_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${ION_LIB_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${ION_LIB_DIR})

file(MAKE_DIRECTORY ${ION_BIN_DIR})
file(MAKE_DIRECTORY ${ION_LIB_DIR})
file(MAKE_DIRECTORY ${ION_INC_DIR})


# Collect lib sources + headers
file(GLOB ION_SOURCES ${ION_SRC_DIR}/*/*.cpp)
file(GLOB ION_HEADERS ${ION_SRC_DIR}/*/*.h*)

list(FILTER ION_SOURCES EXCLUDE REGEX "${ION_SRC_DIR}/tools/.*")

foreach(include ${ION_HEADERS})
	message("-- Copying ${include}")
	configure_file(${include} ${ION_INC_DIR} COPYONLY)
endforeach()


# Build shared library
add_library(ion SHARED ${ION_SOURCES})

target_include_directories(ion PUBLIC
    $<BUILD_INTERFACE:${ION_INC_DIR}/../>
    $<BUILD_INTERFACE:${ION_SRC_DIR}/image/stb>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(ion PRIVATE 
    OpenSSL::SSL OpenSSL::Crypto 
    CURL::libcurl ZLIB::ZLIB PNG::PNG
    ${LIBUNWIND} ${LIBUUID} 
    ${LIBBFD} ${LIBDL}
)

target_compile_features(ion PUBLIC cxx_std_20)
target_compile_options(ion PUBLIC -g -O3 -mavx2)

# Resolve local dependencies
set_target_properties(ion PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")


# Installation (optional)
install(TARGETS ion EXPORT ionConfig DESTINATION lib)
install(EXPORT ionConfig DESTINATION share/ion/cmake)
install(DIRECTORY ${ION_INC_DIR} DESTINATION include)

# Add subdirectories
add_subdirectory(cpp/tools)