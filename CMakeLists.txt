cmake_minimum_required(VERSION 3.21)

project(SimpleChineseInput VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

set(COMMONLIB_SSE_DIR "" CACHE PATH "Path to CommonLibSSE-NG")
if(NOT COMMONLIB_SSE_DIR)
	message(FATAL_ERROR "Pass -DCOMMONLIB_SSE_DIR=<path to CommonLibSSE-NG>.")
endif()

set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK OFF CACHE BOOL "" FORCE)

add_subdirectory("${COMMONLIB_SSE_DIR}" "${CMAKE_BINARY_DIR}/CommonLibSSE")

find_package(spdlog CONFIG REQUIRED)

find_path(DETOURS_INCLUDE_DIRS "detours/detours.h" REQUIRED)
find_library(DETOURS_LIBRARY NAMES detours REQUIRED)

add_library(imgui STATIC
	third_party/imgui/imgui.cpp
	third_party/imgui/imgui_draw.cpp
	third_party/imgui/imgui_tables.cpp
	third_party/imgui/imgui_widgets.cpp
	third_party/imgui/imgui_impl_dx11.cpp
)

target_include_directories(imgui PUBLIC third_party/imgui)
target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS)
target_compile_options(imgui PRIVATE /MP /EHsc /utf-8)

add_library(SimpleChineseInput SHARED
	src/main.cpp
	src/Cicero.cpp
	src/ImeHost.cpp
	src/InputPanel.cpp
	src/Utils.cpp
	src/Hooks/InputManager.cpp
	src/Hooks/RendererManager.cpp
	src/Hooks/ScaleformManager.cpp
	src/Hooks/WindowsManager.cpp
	src/PCH.h
)

target_include_directories(SimpleChineseInput
	PRIVATE
		src
		"${DETOURS_INCLUDE_DIRS}"
		third_party/imgui
)

target_compile_definitions(SimpleChineseInput
	PRIVATE
		UNICODE
		_UNICODE
		NOMINMAX
)

if(MSVC)
	target_compile_options(SimpleChineseInput
		PRIVATE
			/MP
			/EHsc
			/permissive-
			/utf-8
			/Zc:__cplusplus
	)
endif()

target_link_libraries(SimpleChineseInput
	PRIVATE
		CommonLibSSE::CommonLibSSE
		spdlog::spdlog
		imgui
		"${DETOURS_LIBRARY}"
		imm32
		ole32
		oleaut32
		user32
		dinput8
		dxguid
		d3d11
)

set_target_properties(SimpleChineseInput
	PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
		RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
		RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
)
