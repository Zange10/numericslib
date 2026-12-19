#ifndef INTEGRATION_TEST_EULER_H
#define INTEGRATION_TEST_EULER_H

#include "data/numericslib_datatool.h"
#include "integrators/numericslib_integrators.h"

DataArrayN * run_euler_prop(double *x0, ODEParams params, double total_prop_time, double step, bool store_intermediate_states);


#endif //INTEGRATION_TEST_EULER_H