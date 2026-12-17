cmake_minimum_required(VERSION 3.20)
project(ArunAttoLang VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ASTRA_USE_LLVM "Link against system LLVM C++ libraries for direct object emission" OFF)

add_library(astra_runtime STATIC
    runtime/system/astra_rt.c
    runtime/memory/arena.c
)
target_include_directories(astra_runtime PUBLIC runtime/system runtime/memory)

set(AFC_SOURCES
    compiler/main.cpp
    compiler/lexer/Lexer.cpp
    compiler/parser/Parser.cpp
    compiler/semantic/SemanticAnalyzer.cpp
    compiler/codegen/AstraIRGen.cpp
    compiler/optimizer/Optimizer.cpp
    compiler/codegen/LLVMIRGen.cpp
    compiler/codegen/CppBackend.cpp
)

if(ASTRA_USE_LLVM)
    find_package(LLVM REQUIRED CONFIG)
    message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION} at ${LLVM_DIR}")
    list(APPEND AFC_SOURCES llvm-backend/LLVMBackend.cpp)
endif()

add_executable(afc ${AFC_SOURCES})
target_include_directories(afc PRIVATE compiler llvm-backend)

if(MSVC)
    target_compile_options(afc PRIVATE /W4)
else()
    target_compile_options(afc PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(ASTRA_USE_LLVM)
    target_compile_definitions(afc PRIVATE ASTRA_HAS_LLVM=1)
    target_include_directories(afc PRIVATE ${LLVM_INCLUDE_DIRS})
    llvm_map_components_to_libnames(llvm_libs core support irreader target mc x86 aarch64)
    target_link_libraries(afc PRIVATE ${llvm_libs})
endif()

enable_testing()
add_test(NAME hello_milestone COMMAND afc ${CMAKE_SOURCE_DIR}/language/examples/hello.astra --emit-llvm)
add_test(NAME functions_milestone COMMAND afc ${CMAKE_SOURCE_DIR}/language/examples/functions.astra --emit-llvm)
