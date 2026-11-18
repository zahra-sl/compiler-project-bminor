cmake_minimum_required(VERSION 3.16)

project(BMinorFrontEnd VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(bminor_core STATIC
    src/common/SourceFile.cpp
    src/common/Diagnostics.cpp
    src/lexer/Token.cpp
    src/lexer/Lexer.cpp
    src/ast/Ast.cpp
    src/ast/AstPrinter.cpp
    src/parser/Parser.cpp
    src/frontend/FrontEnd.cpp
    src/highlight/SemanticClassifier.cpp
    src/highlight/AnsiRenderer.cpp
    src/highlight/HtmlRenderer.cpp
    src/cli/CommandLine.cpp
    src/cli/Application.cpp
)
target_include_directories(bminor_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(bminor_core PUBLIC /W4 /utf-8)
else()
    target_compile_options(bminor_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(bminor
    src/main.cpp
    src/cli/ProgramArguments.cpp
)
target_link_libraries(bminor PRIVATE bminor_core)
if(WIN32)
    target_link_libraries(bminor PRIVATE shell32)
endif()

enable_testing()

add_executable(bminor_tests
    tests/TestFramework.cpp
    tests/SourceFileTests.cpp
    tests/DiagnosticsTests.cpp
    tests/LexerTests.cpp
    tests/LexerLiteralTests.cpp
    tests/AstTests.cpp
    tests/ParserExpressionTests.cpp
    tests/ParserDeclarationTests.cpp
    tests/ParserStatementTests.cpp
    tests/ParserRecoveryTests.cpp
    tests/ClassifierTests.cpp
    tests/AnsiRendererTests.cpp
    tests/HtmlRendererTests.cpp
    tests/ApplicationTests.cpp
    tests/ExampleTests.cpp
)
target_link_libraries(bminor_tests PRIVATE bminor_core)
target_include_directories(bminor_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_compile_definitions(bminor_tests PRIVATE BMINOR_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")

if(WIN32)
    foreach(program bminor bminor_tests)
        if(MSVC)
            target_link_options(${program} PRIVATE /STACK:16777216)
        else()
            target_link_options(${program} PRIVATE -Wl,--stack,16777216)
        endif()
    endforeach()
endif()

add_test(NAME unit_tests COMMAND bminor_tests)

set(EXAMPLE_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/example_output)
file(MAKE_DIRECTORY ${EXAMPLE_OUTPUT_DIR})
foreach(group valid invalid)
    if(group STREQUAL "valid")
        set(expected_status 0)
    else()
        set(expected_status 1)
    endif()
    file(GLOB example_files RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/examples/${group}
         ${CMAKE_CURRENT_SOURCE_DIR}/examples/${group}/*.bminor)
    foreach(example ${example_files})
        add_test(NAME cli_${group}_${example}
                 COMMAND ${CMAKE_COMMAND}
                         -DBMINOR=$<TARGET_FILE:bminor>
                         -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/examples/${group}
                         -DFILE=${example}
                         -DOUTPUT_DIR=${EXAMPLE_OUTPUT_DIR}
                         -DEXPECTED_STATUS=${expected_status}
                         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/RunExample.cmake)
    endforeach()
endforeach()

set(SAMPLE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/samples)
add_custom_target(samples
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SAMPLE_DIR}
    COMMAND $<TARGET_FILE:bminor> --html factorial.bminor -o ${SAMPLE_DIR}/factorial.html
    COMMAND $<TARGET_FILE:bminor> --html bubble_sort.bminor -o ${SAMPLE_DIR}/bubble_sort.html
    COMMAND $<TARGET_FILE:bminor> --ansi factorial.bminor -o ${SAMPLE_DIR}/factorial.ansi.txt
    COMMAND $<TARGET_FILE:bminor> --tokens factorial.bminor -o ${SAMPLE_DIR}/factorial.tokens.txt
    COMMAND $<TARGET_FILE:bminor> --ast factorial.bminor -o ${SAMPLE_DIR}/factorial.ast.txt
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/examples/valid
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR}/examples/invalid
            $<TARGET_FILE:bminor> --html syntax_errors.bminor -o ${SAMPLE_DIR}/syntax_errors.html || ${CMAKE_COMMAND} -E true
    COMMAND ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR}/examples/invalid
            $<TARGET_FILE:bminor> --html lexical_errors.bminor -o ${SAMPLE_DIR}/lexical_errors.html || ${CMAKE_COMMAND} -E true
    DEPENDS bminor
    VERBATIM)
