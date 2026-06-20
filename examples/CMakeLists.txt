# Examples for the integer fixed-point library

# C example
add_executable(basic_c basic.c)
target_link_libraries(basic_c PRIVATE fx::fx)

# C++ example
add_executable(basic_cpp basic.cpp)
target_link_libraries(basic_cpp PRIVATE fx::fx)
