# Apply Cabbage-specific fixes to the fetched clap-wrapper dependency.
function(apply_clap_wrapper_patches)
    set(CLAP_WRAPPER_SOURCE_DIR "${FETCHCONTENT_BASE_DIR}/clap-wrapper-src")
    set(PATCH_DIR ${CMAKE_SOURCE_DIR}/cmake/patches)
    set(AUV2_INITIALIZE_PATCH ${PATCH_DIR}/clap-wrapper-auv2-initialize-format.patch)

    if(NOT EXISTS ${CLAP_WRAPPER_SOURCE_DIR})
        message(STATUS "Clap-wrapper source not found yet (will be patched when available)")
        return()
    endif()

    if(NOT EXISTS ${AUV2_INITIALIZE_PATCH})
        message(WARNING "  ✗ Patch file not found: ${AUV2_INITIALIZE_PATCH}")
        return()
    endif()

    execute_process(
        COMMAND patch -p1 -N --dry-run
        INPUT_FILE ${AUV2_INITIALIZE_PATCH}
        WORKING_DIRECTORY ${CLAP_WRAPPER_SOURCE_DIR}
        RESULT_VARIABLE PATCH_TEST_RESULT
        OUTPUT_QUIET
        ERROR_QUIET
    )

    if(PATCH_TEST_RESULT EQUAL 0)
        execute_process(
            COMMAND patch -p1 -N
            INPUT_FILE ${AUV2_INITIALIZE_PATCH}
            WORKING_DIRECTORY ${CLAP_WRAPPER_SOURCE_DIR}
            RESULT_VARIABLE PATCH_RESULT
            OUTPUT_VARIABLE PATCH_OUTPUT
            ERROR_VARIABLE PATCH_ERROR
        )

        if(PATCH_RESULT EQUAL 0)
            message(STATUS "  ✓ Applied AUv2 Initialize format validation patch")
        else()
            message(WARNING "  ✗ Failed to apply AUv2 Initialize patch: ${PATCH_ERROR}")
        endif()
    else()
        message(STATUS "  - AUv2 Initialize patch already applied or not needed")
    endif()
endfunction()
