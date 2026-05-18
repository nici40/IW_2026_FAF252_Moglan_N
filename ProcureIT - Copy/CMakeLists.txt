cmake_minimum_required(VERSION 3.14)
project(ProcureIT VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
  GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

# Exclude src/structures/ — those are template-only headers; .cpp files are empty
file(GLOB_RECURSE SOURCES
  "src/models/*.cpp"
  "src/engine/*.cpp"
  "src/ui/*.cpp"
)
# Remove any zero-byte / comment-only stubs that may slip through
list(FILTER SOURCES EXCLUDE REGEX ".*structures.*")

add_executable(ProcureIT main.cpp ${SOURCES})

target_include_directories(ProcureIT PRIVATE include)

target_link_libraries(ProcureIT PRIVATE
  ftxui::screen
  ftxui::dom
  ftxui::component
)

if(MSVC)
  target_compile_options(ProcureIT PRIVATE /W4 /WX-)
else()
  target_compile_options(ProcureIT PRIVATE -Wall -Wextra)
endif()
