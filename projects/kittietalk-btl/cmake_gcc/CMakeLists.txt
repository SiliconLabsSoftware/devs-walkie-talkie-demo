# Define minimal required version of CMake.
cmake_minimum_required(VERSION "3.25")

# Project definition
project(
	kittietalk-btl
	VERSION 1.0
	LANGUAGES C CXX ASM
)

# Include the definition of the slc_kittietalk-btl target,
# which contains the content of the SLC project
include(kittietalk-btl.cmake)

add_executable(kittietalk-btl
    # Add additional sources here
)

target_include_directories(kittietalk-btl PUBLIC
    # Add additional include paths here
)

target_compile_definitions(kittietalk-btl PUBLIC
    # Add additional macros here
)

target_compile_options(kittietalk-btl PUBLIC
    # Set additional compiler flags here
)

target_link_options(kittietalk-btl PUBLIC
    # Set additional linker flags here
)

# Link with the content defined in the SLC project
target_link_libraries(kittietalk-btl PRIVATE
    slc
)

# Include managed project content if available
include(kittietalk-btl_project.cmake OPTIONAL RESULT_VARIABLE managed_project)
if(managed_project)
    message(STATUS "Using managed project content from ${managed_project}")
endif()

# Force the gcc linker command
set_target_properties(kittietalk-btl PROPERTIES LINKER_LANGUAGE C)

# Create .bin, .hex and .s37 artifacts after building the project
add_custom_command(TARGET kittietalk-btl
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_SREC_CMD} "$<TARGET_FILE:kittietalk-btl>" "$<TARGET_FILE_DIR:kittietalk-btl>/$<TARGET_FILE_BASE_NAME:kittietalk-btl>.s37"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_IHEX_CMD} "$<TARGET_FILE:kittietalk-btl>" "$<TARGET_FILE_DIR:kittietalk-btl>/$<TARGET_FILE_BASE_NAME:kittietalk-btl>.hex"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_BIN_CMD}  "$<TARGET_FILE:kittietalk-btl>" "$<TARGET_FILE_DIR:kittietalk-btl>/$<TARGET_FILE_BASE_NAME:kittietalk-btl>.bin"
)

# Run post-build pipeline to perform additional post-processing
if(post_build_command)
add_custom_command(TARGET kittietalk-btl
    POST_BUILD
    WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/..
    COMMAND ${post_build_command}
)
endif()
