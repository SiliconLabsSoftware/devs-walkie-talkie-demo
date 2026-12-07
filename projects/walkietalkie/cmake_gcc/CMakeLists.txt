# Define minimal required version of CMake.
cmake_minimum_required(VERSION "3.25")

# Project definition
project(
	walkietalkie
	VERSION 1.0
	LANGUAGES C CXX ASM
)

set(APP_PATH "${CMAKE_CURRENT_LIST_DIR}/..")
set(COMMON_PATH "${CMAKE_CURRENT_LIST_DIR}/../../../common")
set(THIRD_PARTY_PATH "${CMAKE_CURRENT_LIST_DIR}/../../../third_party")
set(COMMON_RESOURCE_MANIFEST "${CMAKE_CURRENT_LIST_DIR}/../embedded_resources.toml")

# Include the definition of the slc_walkietalkie target,
# which contains the content of the SLC project
include(walkietalkie.cmake)

target_include_directories(slc PUBLIC
    ${APP_PATH}
)

target_compile_options(slc PUBLIC
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-mtune=cortex-m33>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-O2>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-frename-registers>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fgcse-after-reload>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-floop-interchange>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fpredictive-commoning>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fsplit-loops>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fsplit-paths>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-ftree-partial-pre>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-funswitch-loops>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fipa-cp-clone>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-floop-unroll-and-jam>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fpeel-loops>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-ftree-loop-distribution>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fversion-loops-for-strides>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fivopts>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fstdarg-opt>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fno-delete-null-pointer-checks>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fno-tree-loop-distribute-patterns>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-gdwarf-4>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-g3>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-funwind-tables>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fasynchronous-unwind-tables>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fno-dwarf2-cfi-asm>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fvar-tracking-assignments>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fno-optimize-sibling-calls>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fno-omit-frame-pointer>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-mno-omit-leaf-frame-pointer>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-mno-sched-prolog>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-mtpcs-frame>"
#   "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-mtpcs-leaf-frame>"
)

# Include shared and third-party targets maintained outside the generated project.
include("${COMMON_PATH}/build/common.cmake")
include("${THIRD_PARTY_PATH}/build/opus.cmake")
include("${THIRD_PARTY_PATH}/build/hxcmod.cmake")

add_executable(walkietalkie
    # Add additional sources here
)

target_include_directories(walkietalkie PUBLIC
    # Add additional include paths here
)

target_compile_definitions(walkietalkie PUBLIC
    # Add additional macros here
)

target_compile_options(walkietalkie PUBLIC
    # Set additional compiler flags here
)

target_link_options(walkietalkie PUBLIC
    # Set additional linker flags here
)

# Link with the content defined in the SLC project
target_link_libraries(walkietalkie PRIVATE
    common
    hxcmod
    opus
    slc
)

# Include managed project content if available
include(walkietalkie_project.cmake OPTIONAL RESULT_VARIABLE managed_project)
if(managed_project)
    message(STATUS "Using managed project content from ${managed_project}")
endif()

# Force the gcc linker command
set_target_properties(walkietalkie PROPERTIES LINKER_LANGUAGE C)

# Create .bin, .hex and .s37 artifacts after building the project
add_custom_command(TARGET walkietalkie
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_SREC_CMD} "$<TARGET_FILE:walkietalkie>" "$<TARGET_FILE_DIR:walkietalkie>/$<TARGET_FILE_BASE_NAME:walkietalkie>.s37"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_IHEX_CMD} "$<TARGET_FILE:walkietalkie>" "$<TARGET_FILE_DIR:walkietalkie>/$<TARGET_FILE_BASE_NAME:walkietalkie>.hex"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_BIN_CMD}  "$<TARGET_FILE:walkietalkie>" "$<TARGET_FILE_DIR:walkietalkie>/$<TARGET_FILE_BASE_NAME:walkietalkie>.bin"
)

# Run post-build pipeline to perform additional post-processing
if(post_build_command)
add_custom_command(TARGET walkietalkie
    POST_BUILD
    WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/..
    COMMAND ${post_build_command}
)
endif()
