# The Windows toolchain the suite is built with, taken from the x64 SDK environment of the invoking shell.
find_program(CMAKE_C_COMPILER NAMES $ENV{SPARKLE_CLANG_CL_EXE} clang-cl REQUIRED)
set(CMAKE_CXX_COMPILER "${CMAKE_C_COMPILER}" CACHE FILEPATH "Sparkle Windows C++ compiler")
get_filename_component(_sparkle_llvm_bin "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(CMAKE_LINKER NAMES lld-link PATHS "${_sparkle_llvm_bin}" NO_DEFAULT_PATH REQUIRED)
set(CMAKE_LINKER_TYPE LLD CACHE STRING "Sparkle Windows linker type")
find_program(CMAKE_RC_COMPILER NAMES rc REQUIRED)
