option (ENB_ASAN_UBSAN "Enable address and undefined behavior sanitizer" OFF)
option (ENB_TSAN "Enable thread sanitizer" OFF)

function(enable_sanitizers target)

    if (ENB_ASAN_UBSAN AND ENB_TSAN)
        message(FATAL_ERROR "These sanitizers are not compatible")
    endif()

    if (MSVC)
        if (ENB_ASAN_UBSAN)
            target_compile_options(${target} PRIVATE /fsanitize=address)
        endif()
        return()
    endif()

    if (NOT MSVC)
        if (ENB_ASAN_UBSAN)
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined
                -fno-omit-frame-pointer)

            target_link_options(${target} PRIVATE
                -fsanitize=address,undefined)
        elseif(ENB_TSAN)
            target_compile_options(${target} PRIVATE
                -fsanitize=thread
                -fno-omit-frame-pointer)

            target_link_options(${target} PRIVATE
                -fsanitize=thread)
        endif()
    endif()

endfunction()