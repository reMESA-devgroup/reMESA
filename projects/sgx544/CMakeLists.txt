cmake_minimum_required(VERSION 3.16)
project(sgx544_re C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(sgx544 STATIC
    src/phas.c
    src/clip.c
    src/stream.c
    src/isa_bytes.c
    src/registers.c
    src/heaps.c
    src/draw_count.c
    src/capabilities.c
    src/pds_aux.c
    src/pds_pixel_aux.c
    src/pds_secondary.c
    src/pds_stage_state.c
    src/texture_state.c
    src/usse_fragment_codegen.c
    src/bridge_kick.c)
target_sources(sgx544 PRIVATE src/usp.c)
target_include_directories(sgx544 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(sgx544 PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(sgx544-inspect tools/sgx544_inspect.c)
target_link_libraries(sgx544-inspect PRIVATE sgx544)
target_compile_options(sgx544-inspect PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
add_executable(test_sgx544 tests/host/test_sgx544.c)
target_link_libraries(test_sgx544 PRIVATE sgx544)
target_compile_options(test_sgx544 PRIVATE -Wall -Wextra -Wpedantic -Werror)
add_test(NAME sgx544-host-contracts COMMAND test_sgx544)

add_executable(test_bridge_kick tests/host/test_bridge_kick.c)
target_compile_options(test_bridge_kick PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_bridge_kick PRIVATE sgx544)
add_test(NAME services-bridge-kick COMMAND test_bridge_kick)

add_executable(test_usp tests/host/test_usp.c)
target_compile_options(test_usp PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_usp PRIVATE sgx544)
add_test(NAME usp-container COMMAND test_usp)

add_executable(test_heaps tests/host/test_heaps.c)
target_compile_options(test_heaps PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_heaps PRIVATE sgx544)
add_test(NAME p5200-heap-records COMMAND test_heaps)

add_executable(test_draw_count tests/host/test_draw_count.c)
target_compile_options(test_draw_count PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_draw_count PRIVATE sgx544)
add_test(NAME p5200-draw-count-helper COMMAND test_draw_count)

target_compile_options(test_sgx544 PRIVATE -UNDEBUG)
add_executable(test_clip tests/host/test_clip.c)
target_compile_options(test_clip PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_clip PRIVATE sgx544)
add_test(NAME clip-links COMMAND test_clip)
set(SGX544_SRV_INIT "" CACHE FILEPATH "Local P5200 init ELF for optional static tests")
if(SGX544_SRV_INIT)
    file(SHA256 "${SGX544_SRV_INIT}" init_digest)
    if(NOT init_digest STREQUAL "e1ec4288c01520aca8d590339220b5b33f8f1f4ddd57b517dd35e52a192e6c78")
        message(FATAL_ERROR "Unrecognized P5200 init binary")
    endif()
    add_test(NAME clip-local-template COMMAND test_clip "${SGX544_SRV_INIT}")
endif()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME phas-roundtrip COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/host/test_phas.py"
        $<TARGET_FILE:sgx544-inspect> ${SGX544_SRV_INIT})
endif()

target_sources(sgx544 PRIVATE src/vector.c)
add_executable(test_vector tests/host/test_vector.c)
target_compile_options(test_vector PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_vector PRIVATE sgx544)
add_test(NAME vector-masks COMMAND test_vector)

add_executable(test_usse_fragment_codegen tests/host/test_usse_fragment_codegen.c)
target_compile_options(test_usse_fragment_codegen PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_usse_fragment_codegen PRIVATE sgx544)
add_test(NAME usse-fragment-codegen COMMAND test_usse_fragment_codegen)

add_executable(test_pds_aux tests/host/test_pds_aux.c)
target_compile_options(test_pds_aux PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_pds_aux PRIVATE sgx544)
add_test(NAME pds-aux-emitter COMMAND test_pds_aux)

add_executable(test_pds_pixel_aux tests/host/test_pds_pixel_aux.c)
target_compile_options(test_pds_pixel_aux PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_pds_pixel_aux PRIVATE sgx544)
add_test(NAME pds-pixel-aux-emitter COMMAND test_pds_pixel_aux)

add_executable(test_pds_secondary tests/host/test_pds_secondary.c)
target_compile_options(test_pds_secondary PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_pds_secondary PRIVATE sgx544)
add_test(NAME pds-secondary-fields COMMAND test_pds_secondary)

add_executable(test_pds_stage_state tests/host/test_pds_stage_state.c)
target_compile_options(test_pds_stage_state PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_pds_stage_state PRIVATE sgx544)
add_test(NAME pds-stage-state-words COMMAND test_pds_stage_state)

add_executable(test_texture_state tests/host/test_texture_state.c)
target_compile_options(test_texture_state PRIVATE -Wall -Wextra -Werror -UNDEBUG)
target_link_libraries(test_texture_state PRIVATE sgx544)
add_test(NAME texture-state-helpers COMMAND test_texture_state)

if(Python3_Interpreter_FOUND)
    add_test(NAME usp-container-cli COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/host/test_usp_cli.py"
        $<TARGET_FILE:sgx544-inspect>)
    add_test(NAME pds-aux-cli COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/host/test_pds_aux_cli.py"
        $<TARGET_FILE:sgx544-inspect>)
endif()

if(Python3_Interpreter_FOUND)
    add_test(NAME pds-register-extractor COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/host/test_pds_register_extract.py")
endif()

if(Python3_Interpreter_FOUND)
    add_test(NAME sgx544-dwarf-layout-extractor COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_sgx544_dwarf_layouts.py")
    add_test(NAME sgx544-dwarf-layout-comparator COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_compare_sgx544_dwarf_layouts.py")
    add_test(NAME uniflex-input-descriptor-extractor COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_uniflex_input_descriptors.py")
endif()

if(Python3_Interpreter_FOUND)
    foreach(tool triangle_packet usse_compare)
        add_test(NAME ${tool} COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_${tool}.py")
    endforeach()
endif()
