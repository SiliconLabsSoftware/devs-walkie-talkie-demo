include("${CMAKE_CURRENT_LIST_DIR}/resources.cmake")

add_library(common OBJECT
    "${COMMON_PATH}/src/common.c"
    "${COMMON_PATH}/src/dma_driver.c"
    "${COMMON_PATH}/src/audiobuf.c"
    "${COMMON_PATH}/src/asrc.c"
    "${COMMON_PATH}/src/sine_table.c"
    "${COMMON_PATH}/src/audio_tone.c"
    "${COMMON_PATH}/src/i2scodec.c"
    "${COMMON_PATH}/src/i2scodec_cli.c"
    "${COMMON_PATH}/src/lqueue.c"
    "${COMMON_PATH}/src/tas2505.c"
    "${COMMON_PATH}/src/max9867.c"
    "${COMMON_PATH}/src/opuscodec.c"
    "${COMMON_PATH}/src/opuscustomcodec.c"
    "${COMMON_PATH}/src/phy.c"
    "${COMMON_PATH}/src/volume_control.c"
    "${COMMON_PATH}/src/radio.c"
    "${COMMON_PATH}/src/i2s.c"
    "${COMMON_PATH}/src/spi2s.c"
    "${COMMON_PATH}/src/wake_lock.c"
    "${COMMON_PATH}/src/gc9a01.c"
    "${COMMON_PATH}/src/dlct13cds1.c"
    "${COMMON_PATH}/src/disp_cli.c"
    "${COMMON_PATH}/src/btn.c"
    "${COMMON_PATH}/src/bkl_timer.c"
    "${COMMON_PATH}/src/channel_control.c"
    "${COMMON_PATH}/src/radio_cli.c"
    "${COMMON_PATH}/src/bcast_cli.c"
    "${COMMON_PATH}/src/atest.c"
    "${COMMON_PATH}/src/rec.c"
    "${COMMON_PATH}/src/loopback.c"
    "${COMMON_PATH}/src/opustest.c"
    "${COMMON_PATH}/src/codec_loopback.c"
    "${COMMON_PATH}/src/mod_player.c"
    "${COMMON_PATH}/src/bcast_receiver.c"
    "${COMMON_PATH}/src/bcast_transmitter.c"
    "${COMMON_PATH}/src/receiver.c"
    "${COMMON_PATH}/src/transmitter.c"
    "${COMMON_PATH}/src/bench.c"
    "${COMMON_PATH}/src/level_test.c"
)

target_include_directories(common PRIVATE
    "${COMMON_PATH}/src"
)

target_include_directories(common PUBLIC
    "${COMMON_PATH}/inc"
    "${THIRD_PARTY_PATH}/include"
)

target_link_libraries(common PRIVATE
    slc
)

target_add_resources(common
    MANIFEST "${COMMON_RESOURCE_MANIFEST}"
)

target_compile_options(common PUBLIC
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wall>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wextra>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-fmessage-length=0>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-pedantic>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wdouble-promotion>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wformat=2>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wmisleading-indentation>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wstrict-aliasing>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Warray-bounds>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wfloat-equal>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wshadow>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wpedantic>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wcast-qual>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wcast-align>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wconversion>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wsign-conversion>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wformat-signedness>"
    "$<$<AND:$<CONFIG:base>,$<COMPILE_LANGUAGE:C>>:-Wfloat-equal>"
)
