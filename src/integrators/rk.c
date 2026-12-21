#include <stdio.h>
#include <math.h>
#include <string.h>

#include "integrators/numericslib_integrators_rk.h"

typedef struct RK_Table {
	int stages;		// number of stages
	int p;			// order of principal solution
	int q;			// order of embedded solution

	double *c;		// Stage nodes
	double *b_p;	// Primary solution weights
	double *b_q;	// Embedded solution weights
} RK_Table;


double k_add(double *k, int num_k, double *a_row) {
	double k_ = 0;
	for(int i = 0; i < num_k; i++) k_ += k[i]*a_row[i];
	return k_;
}

double advance_step_rk(double *x, ODEParams ode, double *step, RK_Table p, double a[p.stages][p.stages], double **k) {
	bool converged = false;
	double h = *step;
	double dt = 0;
	double *x_ = malloc(ode.num_states*sizeof(double));
	double *dxdt = calloc(ode.num_states, sizeof(double));
	double *dp = calloc(ode.num_states, sizeof(double));
	double *dq = calloc(ode.num_states, sizeof(double));

	for(int n = 0; n < 100; n++) {
		for(int s = 0; s < p.stages; s++) {
			memcpy(x_, x, ode.num_states*sizeof(double));
			for(int i = 0; i < ode.num_states; i++) x_[i] += k_add(k[i], s, a[s])*h;
			ode.dxdt_func(x_, dxdt, ode.num_states, ode.params);
			for(int i = 0; i < ode.num_states; i++) k[i][s] = dxdt[i];
		}

		for(int i = 0; i < ode.num_states; i++)
			dp[i] = k_add(k[i], p.stages, p.b_p) * h;

		if(p.q == 0 || !p.b_q || !ode.acc_func) {
			dt = h;
			converged = true;
			break;
		}

		for(int i = 0; i < ode.num_states; i++)
			dq[i] = k_add(k[i], p.stages, p.b_q) * h;

		double max_err = ode.acc_func(dp, dq, ode.num_states, ode.params);

		double factor = max_err == 0 ? 10.0 : 0.9 * pow(1.0 / max_err, 1.0/(p.q+1));
		if(factor > 10.0) factor = 10.0;
		if(factor < 0.1) factor = 0.1;
		double last_h = h;
		h *= factor;

		if(max_err <= 1.0) {
			dt = last_h;
			converged = true;
			break;
		}

		if (fabs(h) < 1e-12 || isinf(h) || isnan(h)) break;
	}

	if(converged) {
		for(int i = 0; i < ode.num_states; i++) x[i] += dp[i];
		*step = h;
	}
	else printf("RK did not converge after 100 iterations");


	free(x_); free(dxdt); free(dp); free(dq);
	return dt;
}

ODEResult run_rk_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, RK_Table p, double a[p.stages][p.stages]) {
	double prop_time = 0;
	ODEResult r = {.t = NULL, .x = NULL, .success = ODE_PROP_FAIL};

	double *k_data = calloc(ode.num_states*p.stages, sizeof(double));
	double **k = calloc(ode.num_states, sizeof(double*));
	for(int i = 0; i < ode.num_states; i++) k[i] = &k_data[i*p.stages];

	if(store_intermediate_states) {
		r.t = data_array1_create();
		r.x = data_arrayn_create(ode.num_states);
		data_array1_append_new(r.t, t);
		data_arrayn_append_new_from_values(r.x, x);
	}


	while(prop_time < total_prop_time - 1e-12) {
		if(prop_time+step > total_prop_time) step = total_prop_time - prop_time;
		double dt = advance_step_rk(x, ode, &step, p, a, k);
		if(dt == 0) {free(k); free(k_data); return r;}
		t += dt; prop_time += dt;
		if(store_intermediate_states) {
			data_array1_append_new(r.t, t);
			data_arrayn_append_new_from_values(r.x, x);
		}
	}

	r.success = ODE_PROP_SUCCESS;

	free(k);
	free(k_data);

	return r;
}










ODEResult run_rk2_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states) {
	double c[2] = {
		0, 1.0/2
	};
	double a[2][2] = {
		{0},
		{1.0/2},
	};
	double b[2] = {
		0, 1
	};

	RK_Table rk_table = {
		.stages = 2,
		.p = 2,
		.q = 0,
		.c = c,
		.b_p = b,
	};

	return run_rk_prop(x, t, ode, total_prop_time, step, store_intermediate_states, rk_table, a);
}