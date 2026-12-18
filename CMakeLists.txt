cmake_minimum_required(VERSION 4.0)
project(numericslib C)

set(CMAKE_C_STANDARD 11)

include_directories(./include)

add_library(numericslib STATIC src/numericslib.c
        src/vec.c
        include/numericslib_vec.h
        src/plane.c
        include/numericslib_plane.h
        src/datatool.c
        include/numericslib_datatool.h
        src/linetool.c
        include/numericslib_linetool.h
        src/data_array_def.h
        include/numericslib_calculus.h
        src/calculus.c
)
