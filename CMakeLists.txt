# CMakeLists.txt: the whole build (DESK-1, DESK-9). Only the manager
# changes it. project/PROJECT.md, "Checks".
cmake_minimum_required(VERSION 3.25)
project(huewire VERSION 0.1.0 LANGUAGES C)

option(WITH_GUI "build the Qt window (gui/)" OFF)
option(HW_ASAN "build with -fsanitize=address,undefined" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
# STYLE-10. -ffp-contract=off and no -ffast-math keep gcs parity (PROJECT.md)
add_compile_options(-Wall -Wextra -Werror -Wshadow -Wvla
	-ffp-contract=off -fPIC)
if(HW_ASAN)
	add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer
		-fno-sanitize-recover=all)
	add_link_options(-fsanitize=address,undefined)
endif()
include_directories(${PROJECT_SOURCE_DIR})
# core/panelsvg packs Plasma's panel SVGs as Python's gzip does
find_package(ZLIB REQUIRED)

# hw_library(name dep...): the folder's every .c as the static library
# hw_<name>, so a worker can add a file without touching CMake
function(hw_library name)
	file(GLOB srcs CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
	add_library(hw_${name} STATIC ${srcs})
	target_link_libraries(hw_${name} PUBLIC ${ARGN})
endfunction()

add_subdirectory(core/text)
add_subdirectory(core/sha256)
add_subdirectory(core/colour)
add_subdirectory(core/theme)
add_subdirectory(core/scheme)
add_subdirectory(core/render)
add_subdirectory(core/tmux)
add_subdirectory(core/ghostty)
add_subdirectory(core/mako)
add_subdirectory(core/fuzzel)
add_subdirectory(core/yazi)
add_subdirectory(core/claude)
add_subdirectory(core/nvimdata)
add_subdirectory(core/nvim)
add_subdirectory(core/hermes)
add_subdirectory(core/spicetify)
add_subdirectory(core/kde)
add_subdirectory(core/panelsvg)
add_subdirectory(core/toml)
add_subdirectory(core/config)
add_subdirectory(sys/paths)
add_subdirectory(sys/library)
add_subdirectory(sys/files)
add_subdirectory(sys/exec)
add_subdirectory(sys/devtools)
add_subdirectory(sys/de_kde)
add_subdirectory(sys/config)
add_subdirectory(sys/apply)
add_subdirectory(cli)

enable_testing()
add_subdirectory(tests)
