cmake_minimum_required(VERSION 3.22.1)
project(angle_host_probe LANGUAGES CXX ASM)

add_library(angle_host_probe SHARED angle_runtime_probe.cpp)
add_library(gles_dispatch_probe SHARED gles_dispatch_probe.cpp)
add_library(gles_proxy SHARED
    gles_proxy.cpp
    gles_proxy_stubs.S
)
set_target_properties(gles_proxy PROPERTIES
    OUTPUT_NAME GLESv2
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

find_library(ANDROID_LIB android REQUIRED)
find_library(LOG_LIB log REQUIRED)
find_library(DL_LIB dl REQUIRED)
find_library(GLESV2_LIB GLESv2 REQUIRED)

target_link_libraries(angle_host_probe PRIVATE ${ANDROID_LIB} ${LOG_LIB} ${DL_LIB})
target_link_libraries(gles_dispatch_probe PRIVATE ${GLESV2_LIB} ${LOG_LIB} ${DL_LIB})
target_link_libraries(gles_proxy PRIVATE ${LOG_LIB} ${DL_LIB})
target_link_options(gles_proxy PRIVATE "-Wl,-soname,libGLESv2.so")

target_compile_options(angle_host_probe PRIVATE -O2 -Wall -Wextra -Werror=return-type)
target_compile_options(gles_dispatch_probe PRIVATE -Wall -Wextra -Werror=return-type)
target_compile_options(gles_proxy PRIVATE -O2 -Wall -Wextra -Werror=return-type)
