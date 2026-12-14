cmake_minimum_required(VERSION 3.16)

project(FGE LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/InitVE.cpp
    external/stb/stb_image.cpp

    src/InitVE.hpp
    external/stb/stb_image.h
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${Vulkan_INCLUDE_DIRS}
    /opt/homebrew/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/external
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Vulkan::Vulkan
    glfw
)

target_link_directories(${PROJECT_NAME} PRIVATE /opt/homebrew/lib)

if(APPLE)
    # target_compile_definitions(${PROJECT_NAME} PRIVATE VK_USE_PLATFORM_METAL_EXT)
    # set_target_properties(${PROJECT_NAME} PROPERTIES
    #     MACOSX_BUNDLE TRUE
    #     MACOSX_BUNDLE_BUNDLE_NAME "VulkanApp"
    #     MACOSX_BUNDLE_GUI_IDENTIFIER "com.vsv.vk"
    #     # This ensures the binary is named 'VK' inside the bundle
    #     OUTPUT_NAME "VK"
    # )

    # set_target_properties(${PROJECT_NAME} PROPERTIES
    #     INSTALL_RPATH "@executable_path/../Frameworks"
    # )
endif()
