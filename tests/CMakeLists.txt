include(FetchContent)

function(fge_add_test TARGET SOURCES DEPENDS)
    add_executable(${TARGET} ${SOURCES})
    target_link_libraries(${TARGET} PRIVATE ${DEPENDS} fgeDoctestMain)
    add_test(NAME ${TARGET} COMMAND ${TARGET} WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

    add_dependencies(${TARGET} FgeClientExeDeps)
endfunction()

set(DOCTEST_NO_INSTALL ON)
FetchContent_Declare(doctest
    GIT_REPOSITORY "https://github.com/doctest/doctest.git"
    GIT_TAG v2.5.3
)
FetchContent_MakeAvailable(doctest)

add_library(fgeDoctestMain STATIC doctestMain.cpp)
target_link_libraries(fgeDoctestMain PUBLIC doctest::doctest)

set(TESTS_DEPENDENCIES
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_mixer::SDL3_mixer
    ${FGE_LIB_NAME}
)

fge_add_test(fgeMatrixTests test_fge_matrix.cpp "${TESTS_DEPENDENCIES}")
fge_add_test(fgeExtraStringTests test_fge_extra_string.cpp "${TESTS_DEPENDENCIES}")
fge_add_test(fgeCallbackTests test_fge_callback.cpp "${TESTS_DEPENDENCIES}")
fge_add_test(fgeTinyUtf8Tests test_fge_tinyutf8.cpp "${TESTS_DEPENDENCIES}")
fge_add_test(fgeTinyUtf8NoExceptTests test_fge_tinyutf8_noexcept.cpp "${TESTS_DEPENDENCIES}")
fge_add_test(fgeNetworkTypeSmoothTests test_fge_networkTypeSmooth.cpp "${FGE_SERVER_LIBS}")
add_dependencies(fgeNetworkTypeSmoothTests FgeServerExeDeps)
fge_add_test(fgeMtuTests test_fge_mtu.cpp "${FGE_SERVER_LIBS}")
add_dependencies(fgeMtuTests FgeServerExeDeps)

if (FGE_BUILD_EXTENSIONS)
    fge_add_test(fgeSignalsTests test_fge_signals.cpp "${TESTS_DEPENDENCIES};${PROJECT_NAME}::Signals")
endif()

# tiny_utf8 tests contain UTF-8 literals
target_compile_options(fgeTinyUtf8Tests PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_compile_options(fgeTinyUtf8NoExceptTests PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
