set(HXCMOD_PATH "${THIRD_PARTY_PATH}/hxcmod")

add_library(hxcmod OBJECT
    "${HXCMOD_PATH}/hxcmod.c"
)

target_include_directories(hxcmod PUBLIC
    "${THIRD_PARTY_PATH}/include"
)

target_compile_definitions(hxcmod PRIVATE
    "HXCMOD_MOD_FILE_IN_ROM"
)

target_link_libraries(hxcmod PRIVATE
    slc
)
