cmake_minimum_required(VERSION 3.0)
project(renderer_Vulkan LANGUAGES C CXX)

find_package(PkgConfig)
pkg_check_modules(RENDERER_VULKAN REQUIRED IMPORTED_TARGET
	vulkan
)

add_library(renderer_Vulkan STATIC
	vulkan.c
)

target_compile_definitions(renderer_OpenGL PRIVATE CIMGUI_DEFINE_ENUMS_AND_STRUCTS=1)

target_link_libraries(renderer_Vulkan
	PkgConfig::RENDERER_VULKAN
	lg_common
)

target_include_directories(renderer_Vulkan
	PRIVATE
		src
)
