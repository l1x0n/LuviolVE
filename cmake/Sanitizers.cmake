option (ENABLE_SANITIZERS "Enable runtime sanitizers" OFF)

function(enable_sanitizer target)
    if (NOT ENABLE_SANITIZERS)
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(
            ${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -g
        )

        target_link_options(
            ${target} PRIVATE
            -fsanitize=address,undefined
        )
    elseif(MSVC)
        target_compile_options(
            ${target} PRIVATE
            /fsanitize=address
        )
    else()
        message(
            WARNING
            "There is no sanitizer configuration for this compiler"
        )
    endif()
endfunction()