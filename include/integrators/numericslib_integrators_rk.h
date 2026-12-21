#ifndef INTEGRATION_TEST_RK_H
#define INTEGRATION_TEST_RK_H


#include "data/numericslib_datatool.h"
#include "integrators/numericslib_integrators.h"

ODEResult run_rk2_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states);

#endif //INTEGRATION_TEST_RK_H