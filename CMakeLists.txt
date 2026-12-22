cmake_minimum_required(VERSION 3.25)

project(tman VERSION 0.1.0 LANGUAGES C CXX)

if(NOT NINTENDO_3DS)
	message(FATAL_ERROR "tman builds only for the 3DS. Use: cmake --preset 3ds")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)

add_subdirectory(third_party/ftpd)
add_subdirectory(third_party/quirc)

file(GLOB_RECURSE TMAN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# Status icons, packed into one texture and embedded as icons_t3x.h.
find_program(TMAN_TEX3DS tex3ds REQUIRED)
file(GLOB TMAN_ICONS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/gfx/*.png")
add_custom_command(
	OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/icons.t3x"
	COMMAND "${TMAN_TEX3DS}" -i "${CMAKE_CURRENT_SOURCE_DIR}/gfx/icons.t3s" -o "${CMAKE_CURRENT_BINARY_DIR}/icons.t3x"
	DEPENDS gfx/icons.t3s ${TMAN_ICONS}
	VERBATIM
)
add_custom_target(tman_icon_atlas DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/icons.t3x")
dkp_set_target_file(tman_icon_atlas "${CMAKE_CURRENT_BINARY_DIR}/icons.t3x")
dkp_add_embedded_binary_library(tman_icons tman_icon_atlas)

add_executable(tman ${TMAN_SOURCES})
target_compile_features(tman PRIVATE cxx_std_23)
# -Wno-psabi: GCC notes about std::format arguments that do not matter inside one binary.
target_compile_options(tman PRIVATE -Wall -Wextra -Werror -Wno-psabi)
target_compile_definitions(tman PRIVATE TMAN_VERSION="${PROJECT_VERSION}")
target_include_directories(tman PRIVATE src)
target_link_libraries(tman PRIVATE ftpd quirc tman_icons citro2d citro3d PkgConfig::CURL)

# The app shows its build time, so version.cpp is compiled again after every change.
file(GLOB_RECURSE TMAN_VERSION_INPUTS CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/src/*.[ch]pp"
	"${CMAKE_CURRENT_SOURCE_DIR}/third_party/*.[ch]"
	"${CMAKE_CURRENT_SOURCE_DIR}/third_party/*.cpp"
)
list(REMOVE_ITEM TMAN_VERSION_INPUTS "${CMAKE_CURRENT_SOURCE_DIR}/src/system/version.cpp")
set_source_files_properties(src/system/version.cpp PROPERTIES
	OBJECT_DEPENDS "${TMAN_VERSION_INPUTS};${TMAN_ICONS};${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
)

include(cmake/cia.cmake)

ctr_generate_smdh(tman.smdh
	NAME "tman"
	DESCRIPTION "Title manager"
	AUTHOR "tman contributors"
	ICON meta/icon.png
)
ctr_create_3dsx(tman SMDH tman.smdh)

tman_create_cia(tman)
