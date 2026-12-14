cmake_minimum_required(VERSION 3.22.1)
project(forumer_android C CXX)

include_directories(${CMAKE_SOURCE_DIR}/libnode/include/node)

set(FORUMER_NATIVE ${CMAKE_SOURCE_DIR}/../../native)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fexceptions -frtti")

set(SODIUM_INCLUDE_DIR ${FORUMER_NATIVE}/third_party/sodium-android/include CACHE PATH "" FORCE)
set(SODIUM_LIBRARY ${FORUMER_NATIVE}/third_party/sodium-android/lib/libsodium.a CACHE FILEPATH "" FORCE)
set(NLOHMANN_JSON_INCLUDE_DIR ${FORUMER_NATIVE}/third_party/include CACHE PATH "" FORCE)
set(SQLite3_INCLUDE_DIR ${FORUMER_NATIVE}/third_party/sqlite CACHE PATH "" FORCE)
set(SQLite3_LIBRARY ${FORUMER_NATIVE}/third_party/sqlite/libsqlite3.a CACHE FILEPATH "" FORCE)

add_library(nlohmann_json::nlohmann_json INTERFACE IMPORTED)
set_target_properties(nlohmann_json::nlohmann_json PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${NLOHMANN_JSON_INCLUDE_DIR}")

add_subdirectory(${FORUMER_NATIVE}/forumer_core ${CMAKE_BINARY_DIR}/forumer_core)

add_library(forumer_engine SHARED
    ${FORUMER_NATIVE}/bridge.cpp
    ${FORUMER_NATIVE}/session.cpp
    ${FORUMER_NATIVE}/storage.cpp
    ${FORUMER_NATIVE}/addon.cpp)
target_include_directories(forumer_engine PRIVATE ${CMAKE_SOURCE_DIR}/libnode/include/node)
target_compile_definitions(forumer_engine PRIVATE NAPI_VERSION=8 NODE_GYP_MODULE_NAME=forumer_engine)
target_link_options(forumer_engine PRIVATE "-Wl,-z,max-page-size=16384" "-Wl,-z,common-page-size=16384")

add_library(native-lib SHARED src/main/cpp/native-lib.cpp)

add_library(libnode SHARED IMPORTED)
set_target_properties(libnode PROPERTIES IMPORTED_LOCATION ${CMAKE_SOURCE_DIR}/libnode/bin/${ANDROID_ABI}/libnode.so)

find_library(log-lib log)

target_link_options(native-lib PRIVATE "-Wl,-z,max-page-size=16384" "-Wl,-z,common-page-size=16384")
target_link_libraries(forumer_engine forumer_core libnode ${log-lib})

# The Logos Storage node (full pictures and videos), when it has been built:
# native/storage/build-libstorage.sh. Without it the app works as before and
# says that this build can't fetch or send full pictures and videos.
set(STORAGE_DIR ${FORUMER_NATIVE}/storage)
set(STORAGE_LIB ${STORAGE_DIR}/lib/${ANDROID_ABI}/libstorage.so)
if(EXISTS ${STORAGE_LIB})
    message(STATUS "Forumer: building with the storage node (${STORAGE_LIB})")
    add_library(forumer_tinycbor STATIC
        ${STORAGE_DIR}/include/tinycbor/cborencoder.c
        ${STORAGE_DIR}/include/tinycbor/cborencoder_close_container_checked.c
        ${STORAGE_DIR}/include/tinycbor/cborparser.c
        ${STORAGE_DIR}/include/tinycbor/cborparser_dup_string.c
        ${STORAGE_DIR}/include/tinycbor/cborerrorstrings.c)
    target_include_directories(forumer_tinycbor PUBLIC ${STORAGE_DIR}/include ${STORAGE_DIR}/include/tinycbor)
    add_library(storage SHARED IMPORTED)
    set_target_properties(storage PROPERTIES IMPORTED_LOCATION ${STORAGE_LIB})
    target_compile_definitions(forumer_engine PRIVATE FORUMER_STORAGE=1)
    target_link_libraries(forumer_engine forumer_tinycbor storage)
else()
    message(STATUS "Forumer: no storage node (run native/storage/build-libstorage.sh to add one)")
endif()
target_link_libraries(native-lib libnode ${log-lib})
