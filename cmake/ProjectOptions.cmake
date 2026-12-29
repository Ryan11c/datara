# PRIVATE so anyone linking datara doesn't get stuck with our warning flags.
function(datara_set_options target)
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
    target_compile_options(${target} PRIVATE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        $<$<BOOL:${DATARA_WARNINGS_AS_ERRORS}>:-Werror>
    )
    if(DATARA_SANITIZER)
        target_compile_options(${target} PRIVATE
            -fsanitize=${DATARA_SANITIZER} -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=${DATARA_SANITIZER})
    endif()
endfunction()
