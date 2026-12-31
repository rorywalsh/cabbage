# Apply Cabbage-specific fixes to the fetched clap-wrapper dependency.
function(apply_clap_wrapper_patch patch_file description)
    if(NOT EXISTS ${patch_file})
        message(WARNING "  ✗ Patch file not found: ${patch_file}")
        return()
    endif()

    execute_process(
        COMMAND patch -p1 -N --dry-run
        INPUT_FILE ${patch_file}
        WORKING_DIRECTORY ${CLAP_WRAPPER_SOURCE_DIR}
        RESULT_VARIABLE PATCH_TEST_RESULT
        OUTPUT_QUIET
        ERROR_QUIET
    )

    if(PATCH_TEST_RESULT EQUAL 0)
        execute_process(
            COMMAND patch -p1 -N
            INPUT_FILE ${patch_file}
            WORKING_DIRECTORY ${CLAP_WRAPPER_SOURCE_DIR}
            RESULT_VARIABLE PATCH_RESULT
            OUTPUT_VARIABLE PATCH_OUTPUT
            ERROR_VARIABLE PATCH_ERROR
        )

        if(PATCH_RESULT EQUAL 0)
            message(STATUS "  ✓ Applied ${description} patch")
        else()
            message(WARNING "  ✗ Failed to apply ${description} patch: ${PATCH_ERROR}")
        endif()
    else()
        message(STATUS "  - ${description} patch already applied or not needed")
    endif()
endfunction()

function(apply_clap_wrapper_patches)
    set(CLAP_WRAPPER_SOURCE_DIR "${FETCHCONTENT_BASE_DIR}/clap-wrapper-src")
    set(PATCH_DIR ${CMAKE_SOURCE_DIR}/cmake/patches)

    if(NOT EXISTS ${CLAP_WRAPPER_SOURCE_DIR})
        message(STATUS "Clap-wrapper source not found yet (will be patched when available)")
        return()
    endif()

    apply_clap_wrapper_patch(
        ${PATCH_DIR}/clap-wrapper-auv2-initialize-format.patch
        "AUv2 Initialize format validation"
    )
    apply_clap_wrapper_patch(
        ${PATCH_DIR}/clap-wrapper-auv2-idle-lock.patch
        "AUv2 idle lock deadlock fix"
    )
    apply_clap_wrapper_patch(
        ${PATCH_DIR}/clap-wrapper-auv2-midi-output-port-index.patch
        "AUv2 MIDI output port index fix"
    )
endfunction()
