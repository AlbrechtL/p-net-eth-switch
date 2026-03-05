cmake_minimum_required(VERSION 3.16)

project(p_net_eth_switch LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(USE_LOCAL_PNET_SUBMODULE "Use external/p-net headers" ON)

set(PNET_SUBMODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/p-net")
set(PNET_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/pnet_generated")

if(USE_LOCAL_PNET_SUBMODULE)
	set(PNET_INCLUDE_DIR "${PNET_SUBMODULE_DIR}/include")
else()
	set(PNET_INCLUDE_DIR "" CACHE PATH "Path to p-net include directory")
endif()

if(NOT EXISTS "${PNET_INCLUDE_DIR}/pnet_api.h")
	message(FATAL_ERROR "Could not find pnet_api.h. Set PNET_INCLUDE_DIR or initialize submodule.")
endif()

add_executable(pn_switch_discovery
	src/main.c
	src/pn_app.c
	src/pn_callbacks.c
)

target_include_directories(pn_switch_discovery
	PRIVATE
		${PNET_INCLUDE_DIR}
		${PNET_GENERATED_INCLUDE_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

find_library(PNET_LIBRARY NAMES pnet)
if(PNET_LIBRARY)
	target_link_libraries(pn_switch_discovery PRIVATE ${PNET_LIBRARY})
else()
	message(WARNING "libpnet was not found in linker search path. Add it manually for final linking.")
	target_sources(pn_switch_discovery PRIVATE src/pnet_stub.c)
	target_compile_definitions(pn_switch_discovery PRIVATE PN_SWITCH_USE_PNET_STUB=1)
endif()

target_compile_definitions(pn_switch_discovery PRIVATE _POSIX_C_SOURCE=200809L)
