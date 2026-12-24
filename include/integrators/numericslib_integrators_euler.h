#ifndef INTEGRATION_TEST_EULER_H
#define INTEGRATION_TEST_EULER_H

#include "data/numericslib_datatool.h"
#include "integrators/numericslib_integrators.h"

ODEResult run_euler_prop(double *x, double t0, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, bool store_intermediate_dxdt);


#endif //INTEGRATION_TEST_EULER_H