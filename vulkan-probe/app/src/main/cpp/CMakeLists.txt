cmake_minimum_required(VERSION 3.22.1)
project(FalkanaVulkanProbe LANGUAGES C CXX)

add_library(falkana_vk_probe SHARED
    src/main/cpp/vulkan_probe.cpp)

target_compile_features(falkana_vk_probe PRIVATE cxx_std_17)
target_compile_options(falkana_vk_probe PRIVATE -Wall -Wextra -Werror=return-type)
target_link_libraries(falkana_vk_probe PRIVATE android log vulkan)
