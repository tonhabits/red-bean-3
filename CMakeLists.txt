cmake_minimum_required(VERSION 3.20)
project(redbean CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Werror)
endif()

add_library(redbean_core
  src/core/crc64.cpp
  src/core/sha256.cpp
  src/core/logic_engine.cpp
  src/core/grounded_reasoner.cpp
  src/core/planner.cpp
  src/core/unify.cpp
  src/core/retrieval_index.cpp
  src/vault/merkle_vault.cpp
  src/vault/knowledge_codec.cpp
  src/vault/vault_store.cpp
)
target_include_directories(redbean_core PUBLIC src)

add_executable(redbean src/main.cpp)
target_link_libraries(redbean PRIVATE redbean_core)

enable_testing()
foreach(t test_crc64 test_sha256 test_logic_engine test_grounded_reasoner test_merkle_vault test_knowledge_codec test_vault_store test_retrieval_index test_planner test_datalog)
  add_executable(${t} tests/${t}.cpp)
  target_link_libraries(${t} PRIVATE redbean_core)
  add_test(NAME ${t} COMMAND ${t})
endforeach()
