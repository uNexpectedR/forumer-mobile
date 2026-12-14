cmake_minimum_required(VERSION 3.16)
project(forumer_engine_host LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT NODE_INCLUDE)
    set(NODE_INCLUDE "/home/ubuntu/.nvm/versions/node/v22.23.3/include/node")
endif()

add_subdirectory(forumer_core)

add_library(forumer_engine SHARED addon.cpp bridge.cpp session.cpp storage.cpp)
set_target_properties(forumer_engine PROPERTIES PREFIX "" SUFFIX ".node" OUTPUT_NAME "forumer_engine")
target_include_directories(forumer_engine PRIVATE "${NODE_INCLUDE}")
target_compile_definitions(forumer_engine PRIVATE NAPI_VERSION=8 NODE_GYP_MODULE_NAME=forumer_engine)
target_link_libraries(forumer_engine PRIVATE forumer_core)
target_compile_options(forumer_engine PRIVATE -fexceptions -frtti)

# The Logos Storage node, when a libstorage built for this machine is given:
# cmake -DFORUMER_STORAGE_LIB=/path/to/libstorage.so (tests/storage only).
if(FORUMER_STORAGE_LIB)
    set(STORAGE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/storage)
    add_library(forumer_tinycbor STATIC
        ${STORAGE_DIR}/include/tinycbor/cborencoder.c
        ${STORAGE_DIR}/include/tinycbor/cborencoder_close_container_checked.c
        ${STORAGE_DIR}/include/tinycbor/cborparser.c
        ${STORAGE_DIR}/include/tinycbor/cborparser_dup_string.c
        ${STORAGE_DIR}/include/tinycbor/cborerrorstrings.c)
    set_target_properties(forumer_tinycbor PROPERTIES LINKER_LANGUAGE C)
    target_include_directories(forumer_tinycbor PUBLIC ${STORAGE_DIR}/include ${STORAGE_DIR}/include/tinycbor)
    target_compile_definitions(forumer_engine PRIVATE FORUMER_STORAGE=1)
    target_link_libraries(forumer_engine PRIVATE forumer_tinycbor ${FORUMER_STORAGE_LIB})
endif()
