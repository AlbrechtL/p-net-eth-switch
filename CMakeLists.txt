cmake_minimum_required(VERSION 3.16)

project(p_net_eth_switch LANGUAGES C)

include(CTest)
option(ENABLE_INTEGRATION_TESTS "Enable scanner integration test" OFF)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(USE_LOCAL_PNET_SUBMODULE "Use external/p-net headers" ON)
option(USE_EMBEDDED_PNET "Build p-net from bundled submodule sources" ON)

set(PNET_SUBMODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/p-net")
set(OSAL_SUBMODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/osal")
set(PNET_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/pnet_generated")

if(USE_LOCAL_PNET_SUBMODULE)
	set(PNET_INCLUDE_DIR "${PNET_SUBMODULE_DIR}/include")
else()
	set(PNET_INCLUDE_DIR "" CACHE PATH "Path to p-net include directory")
endif()

if(NOT EXISTS "${PNET_INCLUDE_DIR}/pnet_api.h")
	message(FATAL_ERROR "Could not find pnet_api.h. Set PNET_INCLUDE_DIR or initialize submodule.")
endif()

if(USE_EMBEDDED_PNET)
	if(NOT EXISTS "${OSAL_SUBMODULE_DIR}/include/osal.h")
		message(FATAL_ERROR "Could not find osal.h. Run: git submodule update --init --recursive")
	endif()

	file(GLOB PNET_COMMON_SOURCES "${PNET_SUBMODULE_DIR}/src/common/*.c")
	file(GLOB PNET_DEVICE_SOURCES "${PNET_SUBMODULE_DIR}/src/device/*.c")
	if(NOT PNET_OPTION_SNMP)
		list(FILTER PNET_COMMON_SOURCES EXCLUDE REGEX ".*/pf_snmp\\.c$")
	endif()

	add_library(pnet_embedded STATIC
		${PNET_COMMON_SOURCES}
		${PNET_DEVICE_SOURCES}
		src/pnal_linux.c
		${OSAL_SUBMODULE_DIR}/src/linux/osal.c
		${OSAL_SUBMODULE_DIR}/src/linux/osal_log.c
	)

	target_include_directories(pnet_embedded
		PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/src
			${PNET_INCLUDE_DIR}
			${PNET_GENERATED_INCLUDE_DIR}
			${PNET_SUBMODULE_DIR}/src
			${PNET_SUBMODULE_DIR}/src/common
			${PNET_SUBMODULE_DIR}/src/device
			${OSAL_SUBMODULE_DIR}/include
			${OSAL_SUBMODULE_DIR}/src/linux
	)

	target_compile_definitions(pnet_embedded PRIVATE _POSIX_C_SOURCE=200809L _GNU_SOURCE)
	target_link_libraries(pnet_embedded PRIVATE pthread)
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

if(USE_EMBEDDED_PNET)
	target_link_libraries(pn_switch_discovery PRIVATE pnet_embedded pthread)
else()
	find_library(PNET_LIBRARY NAMES pnet)
	if(PNET_LIBRARY)
		target_link_libraries(pn_switch_discovery PRIVATE ${PNET_LIBRARY})
	else()
		message(WARNING "libpnet was not found in linker search path. Add it manually for final linking.")
		target_sources(pn_switch_discovery PRIVATE src/pnet_stub.c)
		target_compile_definitions(pn_switch_discovery PRIVATE PN_SWITCH_USE_PNET_STUB=1)
	endif()
endif()

target_compile_definitions(pn_switch_discovery PRIVATE _POSIX_C_SOURCE=200809L)

if(BUILD_TESTING)
	add_executable(test_pn_config
		src/pn_app.c
		src/pn_callbacks.c
		tests/pnet_api_test_stubs.c
		tests/test_pn_config.c
	)

	add_executable(test_pn_callbacks
		src/pn_callbacks.c
		tests/pnet_api_test_stubs.c
		tests/test_pn_callbacks.c
	)

	target_include_directories(test_pn_config
		PRIVATE
			${PNET_INCLUDE_DIR}
			${PNET_GENERATED_INCLUDE_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/src
	)

	target_include_directories(test_pn_callbacks
		PRIVATE
			${PNET_INCLUDE_DIR}
			${PNET_GENERATED_INCLUDE_DIR}
			${CMAKE_CURRENT_SOURCE_DIR}/src
	)

	target_compile_definitions(test_pn_config PRIVATE _POSIX_C_SOURCE=200809L)
	target_compile_definitions(test_pn_callbacks PRIVATE _POSIX_C_SOURCE=200809L)

	add_test(NAME pn_config COMMAND test_pn_config)
	add_test(NAME pn_callbacks COMMAND test_pn_callbacks)

	if(ENABLE_INTEGRATION_TESTS)
		if(NOT DEFINED PN_SCANNER_BIN)
			message(FATAL_ERROR "Set PN_SCANNER_BIN when ENABLE_INTEGRATION_TESTS=ON")
		endif()
		if(NOT DEFINED PN_TEST_INTERFACE)
			message(FATAL_ERROR "Set PN_TEST_INTERFACE when ENABLE_INTEGRATION_TESTS=ON")
		endif()

		add_test(
			NAME pn_scanner_integration
			COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_scanner_integration.sh
				$<TARGET_FILE:pn_switch_discovery>
				${PN_SCANNER_BIN}
				${PN_TEST_INTERFACE}
				${PN_TEST_TARGET_IP}
		)
		set_tests_properties(pn_scanner_integration PROPERTIES LABELS integration)
	endif()
endif()
