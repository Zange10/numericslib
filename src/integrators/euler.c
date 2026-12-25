#include <time.h>

#include "integrators/numericslib_integrators_euler.h"

void advance_step_euler(double t, double *x, ODEParams ode, double step, double *dxdt) {
	ode.dxdt_func(t, x, dxdt, ode.num_states, ode.params);
	for(int i = 0; i < ode.num_states; i++) x[i] += dxdt[i] * step;
}

ODEResult run_euler_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, bool store_intermediate_dxdt) {
	double prop_time = 0;
	ODEResult r = create_ode_result_struct();
	double *dxdt = calloc(ode.num_states, sizeof(double));

	struct timespec start, end;
	clock_gettime(CLOCK_MONOTONIC, &start);

	if(store_intermediate_states || store_intermediate_dxdt) {
		r.t = data_array1_create();
		data_array1_append_new(r.t, t);
	}
	if(store_intermediate_states) {
		r.x = data_arrayn_create(ode.num_states);
		data_arrayn_append_new_from_values(r.x, x);
	}
	if(store_intermediate_dxdt) r.dxdt = data_arrayn_create(ode.num_states);


	while(prop_time < total_prop_time - 1e-12) {
		if(prop_time+step > total_prop_time) step = total_prop_time - prop_time;

		advance_step_euler(t, x, ode, step, dxdt);
		if(store_intermediate_dxdt) data_arrayn_append_new_from_values(r.dxdt, dxdt);

		r.num_steps++;
		t += step; prop_time += step;
		if(store_intermediate_states) data_arrayn_append_new_from_values(r.x, x);
		if(store_intermediate_states || store_intermediate_dxdt) data_array1_append_new(r.t, t);
	}

	if(store_intermediate_dxdt) {
		ode.dxdt_func(t, x, dxdt, ode.num_states, ode.params);
		data_arrayn_append_new_from_values(r.dxdt, dxdt);
	}
	free(dxdt);

	clock_gettime(CLOCK_MONOTONIC, &end);
	double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;
	r.calc_time = elapsed;
	r.success = ODE_PROP_SUCCESS;

	return r;
}