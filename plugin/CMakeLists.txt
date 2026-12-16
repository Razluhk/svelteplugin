cmake_minimum_required(VERSION 3.20)

project(SvelteLexer VERSION 0.4.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static runtime: Notepad++ users do not need the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

configure_file(src/Version.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h @ONLY)

set(THIRD_PARTY ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

# The lexer itself, shared by the plugin DLL and the test program.
add_library(svelte_lexer STATIC src/SvelteLexer.cpp)
target_include_directories(svelte_lexer PUBLIC src ${THIRD_PARTY}/scintilla ${THIRD_PARTY}/lexilla)
target_compile_definitions(svelte_lexer PUBLIC UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(svelte_lexer PUBLIC /W4 /permissive- /utf-8)

add_library(SvelteLexer SHARED src/PluginMain.cpp src/SvelteLexer.rc src/SvelteLexer.def)
target_include_directories(SvelteLexer PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(SvelteLexer PRIVATE svelte_lexer user32)

# lexdump: runs the lexer over a file through the DLL's exports and prints the
# styles. With --check it compares against an expected file (see test/).
add_executable(lexdump test/lexdump.cpp)
target_include_directories(lexdump PRIVATE ${THIRD_PARTY}/scintilla ${THIRD_PARTY}/lexilla)
target_compile_definitions(lexdump PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(lexdump PRIVATE /W4 /permissive- /utf-8)
add_dependencies(lexdump SvelteLexer)

enable_testing()
file(GLOB SAMPLE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/test/samples/*.svelte)
foreach(sample ${SAMPLE_FILES})
    get_filename_component(name ${sample} NAME_WE)
    add_test(NAME lex_${name}
             COMMAND lexdump --dll $<TARGET_FILE:SvelteLexer> --check
                     ${CMAKE_CURRENT_SOURCE_DIR}/test/expected/${name}.txt ${sample})
endforeach()
