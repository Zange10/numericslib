cmake_minimum_required(VERSION 4.0)
project(numericslib C)

set(CMAKE_C_STANDARD 11)

include_directories(./include)

add_library(numericslib STATIC
        src/geometry/vec.c
        include/geometry/numericslib_vec.h
        src/geometry/plane.c
        include/geometry/numericslib_plane.h
        src/data/datatool.c
        include/data/numericslib_datatool.h
        src/analysis/linetool.c
        include/analysis/numericslib_linetool.h
        src/data/data_array_def.h
        include/analysis/numericslib_calculus.h
        src/analysis/calculus.c
        include/integrators/numericslib_integrators.h
        include/geometry/numericslib_geometry.h
        include/analysis/numericslib_analysis.h
        src/geometry/geometry.c
        src/integrators/euler.c
        include/integrators/numericslib_integrators_euler.h
        src/integrators/rk.c
        include/integrators/numericslib_integrators_rk.h
        src/integrators/integrators.c
)
