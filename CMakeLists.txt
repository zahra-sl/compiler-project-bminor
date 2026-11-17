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
)
target_link_libraries(bminor_tests PRIVATE bminor_core)
target_include_directories(bminor_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)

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
