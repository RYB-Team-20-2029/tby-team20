# Purpose: link libpynq (ADC, buttons) into the sound module. Included by RybComms.cmake.
# Owning module: sound.
set(LIBPYNQ_DIR "/home/student/libpynq-5EWC0-2023-v0.2.6" CACHE PATH "libpynq source tree")
 
if(NOT EXISTS "${LIBPYNQ_DIR}/library/libpynq.h")
    message(FATAL_ERROR "sound: ${LIBPYNQ_DIR}/library/libpynq.h does not exist; set -DLIBPYNQ_DIR=<dir>")
endif()
 
# libpynq.h pulls in headers from several of libpynq's folders (lcdconfig.h, ...): add every
# folder that holds a header, except the example applications and the build output.
file(GLOB_RECURSE _snd_pynq_headers "${LIBPYNQ_DIR}/*.h")
set(_snd_pynq_dirs "")
foreach(h IN LISTS _snd_pynq_headers)
    get_filename_component(d "${h}" DIRECTORY)
    if(NOT d MATCHES "/applications(/|$)" AND NOT d MATCHES "/build(/|$)")
        list(APPEND _snd_pynq_dirs "${d}")
    endif()
endforeach()
list(REMOVE_DUPLICATES _snd_pynq_dirs)
 
# Every static library libpynq's build produced, grouped so their order does not matter.
file(GLOB _snd_pynq_libs "${LIBPYNQ_DIR}/build/lib/*.a")
if(NOT _snd_pynq_libs)
    message(FATAL_ERROR "sound: no libraries in ${LIBPYNQ_DIR}/build/lib; build libpynq first")
endif()
message(STATUS "sound: libpynq headers from ${_snd_pynq_dirs}")
message(STATUS "sound: libpynq libraries ${_snd_pynq_libs}")
 
find_package(Threads REQUIRED)
target_include_directories(${RYB_MODULE_TARGET} PRIVATE ${_snd_pynq_dirs})
target_link_libraries(${RYB_MODULE_TARGET} PRIVATE
    -Wl,--start-group ${_snd_pynq_libs} -Wl,--end-group Threads::Threads m)
 