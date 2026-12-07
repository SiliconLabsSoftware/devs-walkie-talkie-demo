include_guard(GLOBAL)

function(target_add_resources target)
  set(options)
  set(oneValueArgs MANIFEST)
  cmake_parse_arguments(RES "${options}" "${oneValueArgs}" "" ${ARGN})

  if(NOT TARGET "${target}")
    message(FATAL_ERROR "target_add_resources: unknown target '${target}'")
  endif()

  if(NOT RES_MANIFEST)
    message(FATAL_ERROR "target_add_resources: MANIFEST is required")
  endif()

  find_package(Python3 REQUIRED COMPONENTS Interpreter)

  get_filename_component(resource_manifest "${RES_MANIFEST}" REALPATH)
  if(NOT EXISTS "${resource_manifest}")
    message(FATAL_ERROR "target_add_resources: manifest not found: ${resource_manifest}")
  endif()

  get_filename_component(resource_manifest_dir "${resource_manifest}" DIRECTORY)
  set(resource_output_dir "${resource_manifest_dir}/autogen")
  set(resource_source "${resource_output_dir}/embedded_resources.S")
  set(resource_header "${resource_output_dir}/embedded_resources.h")
  set(resource_generator "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/generate_embedded_resources.py")
  set(resource_target "${target}_embedded_resources")

  add_custom_command(
    OUTPUT "${resource_source}" "${resource_header}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${resource_output_dir}"
    COMMAND "${Python3_EXECUTABLE}" "${resource_generator}"
            --manifest "${resource_manifest}"
            --asm-out "${resource_source}"
            --header-out "${resource_header}"
    DEPENDS "${resource_manifest}" "${resource_generator}"
    COMMENT "Generating embedded resources from ${resource_manifest}"
    VERBATIM
  )

  add_custom_target("${resource_target}"
    DEPENDS "${resource_source}" "${resource_header}"
  )

  set_source_files_properties("${resource_source}" "${resource_header}" PROPERTIES
    GENERATED TRUE
  )
  set_source_files_properties("${resource_header}" PROPERTIES
    HEADER_FILE_ONLY TRUE
  )

  add_dependencies("${target}" "${resource_target}")
  target_sources("${target}" PRIVATE "${resource_source}" "${resource_header}")
endfunction()
