#include "integrators/numericslib_integrators_euler.h"

void advance_step_euler(double *x, ODEParams ode, double step) {
	double dxdt[ode.num_states];
	ode.dxdt_func(x, dxdt, ode.num_states, ode.params);
	for(int i = 0; i < ode.num_states; i++) x[i] += dxdt[i] * step;
}

DataArrayN * run_euler_prop(double *x, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states) {
	double prop_time = 0;
	DataArrayN *trajectory = NULL;

	if(store_intermediate_states) {
		trajectory = data_arrayn_create(ode.num_states);
		data_arrayn_append_new_from_values(trajectory, x);
	}


	while(prop_time+step < total_prop_time) {
		advance_step_euler(x, ode, step);
		if(store_intermediate_states) data_arrayn_append_new_from_values(trajectory, x);
		prop_time += step;
	}

	if(prop_time < total_prop_time) {
		step = total_prop_time - prop_time;
		advance_step_euler(x, ode, step);
		if(store_intermediate_states) data_arrayn_append_new_from_values(trajectory, x);
	}

	return trajectory;
}