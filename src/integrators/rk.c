#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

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

double advance_step_rk(double t, double *x, ODEParams ode, double *step, RK_Table p, double a[p.stages][p.stages], double **k, double *dxdt0) {
	bool converged = false;
	double h = *step;
	double dt = 0;
	double *dxdt = dxdt0;
	double *x_ = malloc(ode.num_states*sizeof(double));
	double *dp = calloc(ode.num_states, sizeof(double));
	double *dq = calloc(ode.num_states, sizeof(double));

	for(int n = 0; n < 100; n++) {
		for(int s = 0; s < p.stages; s++) {
			if(s == 0 && p.c[0] == 0) {
				for(int i = 0; i < ode.num_states; i++) k[i][s] = dxdt[i];
				continue;
			}
			double t_ = t + h*p.c[s];
			memcpy(x_, x, ode.num_states*sizeof(double));
			for(int i = 0; i < ode.num_states; i++) x_[i] += k_add(k[i], s, a[s])*h;
			ode.dxdt_func(t_, x_, dxdt, ode.num_states, ode.params);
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
	else printf("RK did not converge after 100 iterations\n");


	free(x_); free(dp); free(dq);
	return dt;
}

ODEResult run_rk_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, bool store_intermediate_dxdt, RK_Table p, double a[p.stages][p.stages], bool fsal) {
	double prop_time = 0;
	ODEResult r = create_ode_result_struct();

	struct timespec start, end;
	clock_gettime(CLOCK_MONOTONIC, &start);

	double *k_data = calloc(ode.num_states*p.stages, sizeof(double));
	double **k = calloc(ode.num_states, sizeof(double*));
	double *dxdt = calloc(ode.num_states, sizeof(double));
	for(int i = 0; i < ode.num_states; i++) k[i] = &k_data[i*p.stages];

	if(store_intermediate_states || store_intermediate_dxdt) {
		r.t = data_array1_create();
		data_array1_append_new(r.t, t);
	}
	if(store_intermediate_states) {
		r.x = data_arrayn_create(ode.num_states);
		data_arrayn_append_new_from_values(r.x, x);
	}
	if(store_intermediate_dxdt) r.dxdt = data_arrayn_create(ode.num_states);

	bool is_first = true;

	while(prop_time < total_prop_time - 1e-12) {
		if(prop_time+step > total_prop_time) step = total_prop_time - prop_time;
		if(fsal && !is_first) {
			for(int i = 0; i < ode.num_states; i++) k[i][0] = k[i][p.stages-1];
			for(int i = 0; i < ode.num_states; i++) dxdt[i] = k[i][p.stages-1];
		} else {
			ode.dxdt_func(t, x, dxdt, ode.num_states, ode.params);
		}
		if(store_intermediate_dxdt) data_arrayn_append_new_from_values(r.dxdt, dxdt);
		double dt = advance_step_rk(t, x, ode, &step, p, a, k, dxdt);
		if(dt == 0) {free(k); free(k_data); free(dxdt); return r;}
		r.num_steps++;
		t += dt; prop_time += dt;
		if(store_intermediate_states) data_arrayn_append_new_from_values(r.x, x);
		if(store_intermediate_states || store_intermediate_dxdt) data_array1_append_new(r.t, t);
		is_first = false;
	}

	if(store_intermediate_dxdt) {
		if(fsal && !is_first) for(int i = 0; i < ode.num_states; i++) dxdt[i] = k[i][p.stages-1];
		else ode.dxdt_func(t, x, dxdt, ode.num_states, ode.params);
		data_arrayn_append_new_from_values(r.dxdt, dxdt);
	}


	clock_gettime(CLOCK_MONOTONIC, &end);
	double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;
	r.calc_time = elapsed;
	r.success = ODE_PROP_SUCCESS;

	free(k);
	free(k_data);
	free(dxdt);

	return r;
}











ODEResult run_rk2_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, bool store_intermediate_dxdt) {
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

	return run_rk_prop(x, t, ode, total_prop_time, step, store_intermediate_states, store_intermediate_dxdt, rk_table, a, false);
}

ODEResult run_rk4_prop(double *x, double t, ODEParams ode, double total_prop_time, double step, bool store_intermediate_states, bool store_intermediate_dxdt) {
	double c[4] = {
		0, 1.0/2, 1.0/2, 1.0
	};
	double a[4][4] = {
		{0},
		{1.0/2},
		{0, 1.0/2},
		{0, 0, 1}
	};
	double b[4] = {
		1.0/6, 1.0/3, 1.0/3, 1.0/6
	};

	RK_Table rk_table = {
		.stages = 4,
		.p = 4,
		.q = 0,
		.c = c,
		.b_p = b,
	};

	return run_rk_prop(x, t, ode, total_prop_time, step, store_intermediate_states, store_intermediate_dxdt, rk_table, a, false);
}

ODEResult run_rkf45_prop(double *x, double t, ODEParams ode, double total_prop_time, double init_step, bool store_intermediate_states, bool store_intermediate_dxdt) {
	double h = init_step > 0 ? init_step : total_prop_time / 100;
	if(h > total_prop_time) h = total_prop_time;

	double c[6] = {
		0, 1.0/4, 3.0/8, 12.0/13, 1, 1.0/2
	};
	double a[6][6] = {
		{0},
		{1.0/4},
		{3.0/32, 9.0/32},
		{1932.0/2197, -7200.0/2197, 7296.0/2197},
		{439.0/216, -8, 3680.0/513, -845.0/4104},
		{-8.0/27, 2, -3544.0/2565, 1859.0/4104, -11.0/40}
	};
	double b_4[6] = {
		25.0/216, 0, 1408.0/2565, 2197.0/4104, -1.0/5, 0
	};
	double b_5[6] = {
		16.0/135, 0, 6656.0/12825, 28561.0/56430, -9.0/50, 2.0/55
	};

	RK_Table rk_table = {
		.stages = 6,
		.p = 5,
		.q = 4,
		.c = c,
		.b_p = b_5,
		.b_q = b_4,
	};

	return run_rk_prop(x, t, ode, total_prop_time, h, store_intermediate_states, store_intermediate_dxdt, rk_table, a, false);
}



ODEResult run_dopri54_prop(double *x, double t, ODEParams ode, double total_prop_time, double init_step, bool store_intermediate_states, bool store_intermediate_dxdt) {
	double h = init_step > 0 ? init_step : total_prop_time / 100;
	if(h > total_prop_time) h = total_prop_time;

	double c[7] = {
		0, 1.0/5, 3.0/10, 4.0/5, 8.0/9, 1, 1
	};

	double a[7][7] = {
		{0},
		{1.0/5},
		{3.0/40,			9.0/40},
		{44.0/45,		-56.0/15,		32.0/9},
		{19372.0/6561,	-25360.0/2187,	64448.0/6561,	-212.0/729},
		{9017.0/3168,	-355.0/33,		46732.0/5247,	49.0/176,	-5103.0/18656},
		{35.0/384,		0,				500.0/1113,		125.0/192,	-2187.0/6784,	11.0/84}
	};

	// Fifth-order solution
	double b_5[7] = {
		35.0/384, 0, 500.0/1113, 125.0/192, -2187.0/6784, 11.0/84, 0
	};
	// Fourth-order embedded solution
	double b_4[7] = {
		5179.0/57600, 0, 7571.0/16695, 393.0/640, -92097.0/339200, 187.0/2100, 1.0/40
	};

	RK_Table rk_table = {
		.stages = 7,
		.p = 5,
		.q = 4,
		.c = c,
		.b_p = b_5,
		.b_q = b_4
	};

	return run_rk_prop(x, t, ode, total_prop_time, h, store_intermediate_states, store_intermediate_dxdt, rk_table, a, true);
}

// coefficients from GMAT (https://github.com/ddj116/gmat/blob/master/src/base/propagator/PrinceDormand78.cpp#L131)
ODEResult run_dopri87_prop(double *x, double t, ODEParams ode, double total_prop_time, double init_step, bool store_intermediate_states, bool store_intermediate_dxdt) {
	double h = init_step > 0 ? init_step : total_prop_time / 100;
	if(h > total_prop_time) h = total_prop_time;

	double c[13];
	c[0] = 0.0;
	c[1] = 1.0 / 18.0;
	c[2] = 1.0 / 12.0;
	c[3] = 0.125;
	c[4] = 5.0 / 16.0;
	c[5] = 3.0 / 8.0;
	c[6] = 59.0 / 400.0;
	c[7] = 93.0 / 200.0;
	c[8] = 5490023248.0 / 9719169821.0;
	c[9] = 13.0 / 20.0;
	c[10] = 1201146811.0 / 1299019798.0;
	c[11] =  1.0;
	c[12] =  1.0;

	double a[13][13];


    a[0][0] = 0.0;

    a[1][0] = 1.0 / 18.0;

    a[2][0] = 1.0 / 48.0;
    a[2][1] = 1.0 / 16.0;

    a[3][0] = 1.0 / 32.0;
    a[3][1] = 0.0;
    a[3][2] = 3.0 / 32.0;

    a[4][0] = 5.0 / 16.0;
    a[4][1] = 0.0;
    a[4][2] = -75.0 / 64.0;
    a[4][3] = 75.0 / 64.0;

    a[5][0] = 3.0 / 80.0;
    a[5][1] = 0.0;
    a[5][2] = 0.0;
    a[5][3] = 3.0 / 16.0;
    a[5][4] = 3.0 / 20.0;

    a[6][0] = 29443841.0 / 614563906.0;
    a[6][1] = 0.0;
    a[6][2] = 0.0;
    a[6][3] = 77736538.0 / 692538347.0;
    a[6][4] = -28693883.0 / 1125000000.0;
    a[6][5] = 23124283.0 / 1800000000.0;

    a[7][0] = 16016141.0 / 946692911.0;
    a[7][1] = 0.0;
    a[7][2] = 0.0;
    a[7][3] = 61564180.0 / 158732637.0;
    a[7][4] = 22789713.0 / 633445777.0;
    a[7][5] = 545815736.0 / 2771057229.0;
    a[7][6] = -180193667.0 / 1043307555.0;

    a[8][0] = 39632708.0 / 573591083.0;
    a[8][1] = 0.0;
    a[8][2] = 0.0;
    a[8][3] = -433636366.0 / 683701615.0;
    a[8][4] = -421739975.0 / 2616292301.0;
    a[8][5] = 100302831.0 / 723423059.0;
    a[8][6] = 790204164.0 / 839813087.0;
    a[8][7] = 800635310.0 / 3783071287.0;

    a[9][0] = 246121993.0 / 1340847787.0;
    a[9][1] = 0.0;
    a[9][2] = 0.0;
    a[9][3] = -37695042795.0 / 15268766246.0;
    a[9][4] = -309121744.0 / 1061227803.0;
    a[9][5] = -12992083.0 / 490766935.0;
    a[9][6] = 6005943493.0 / 2108947869.0;
    a[9][7] = 393006217.0 / 1396673457.0;
    a[9][8] = 123872331.0 / 1001029789.0;

    a[10][0] = -1028468189.0 / 846180014.0;
    a[10][1] = 0.0;
    a[10][2] = 0.0;
    a[10][3] = 8478235783.0 / 508512852.0;
    a[10][4] = 1311729495.0 / 1432422823.0;
    a[10][5] = -10304129995.0 / 1701304382.0;
    a[10][6] = -48777925059.0 / 3047939560.0;
    a[10][7] = 15336726248.0 / 1032824649.0;
    a[10][8] = -45442868181.0 / 3398467696.0;
    a[10][9] = 3065993473.0 / 597172653.0;

    a[11][0] = 185892177.0 / 718116043.0;
    a[11][1] = 0.0;
    a[11][2] = 0.0;
    a[11][3] = -3185094517.0 / 667107341.0;
    a[11][4] = -477755414.0 / 1098053517.0;
    a[11][5] = -703635378.0 / 230739211.0;
    a[11][6] = 5731566787.0 / 1027545527.0;
    a[11][7] = 5232866602.0 / 850066563.0;
    a[11][8] = -4093664535.0 / 808688257.0;
    a[11][9] = 3962137247.0 / 1805957418.0;
    a[11][10] = 65686358.0 / 487910083.0;

    a[12][0] = 403863854.0 / 491063109.0;
    a[12][1] = 0.0;
    a[12][2] = 0.0;
    a[12][3] = -5068492393.0 / 434740067.0;
    a[12][4] = -411421997.0 / 543043805.0;
    a[12][5] = 652783627.0 / 914296604.0;
    a[12][6] = 11173962825.0 / 925320556.0;
    a[12][7] = -13158990841.0 / 6184727034.0;
    a[12][8] = 3936647629.0 / 1978049680.0;
    a[12][9] = -160528059.0 / 685178525.0;
    a[12][10] = 248638103.0 / 1413531060.0;
    a[12][11] = 0.0;

	// Eighth-order solution
	double b_8[13];
	b_8[0] = 14005451.0 / 335480064.0;
	b_8[1] =  0.0;
	b_8[2] =  0.0;
	b_8[3] =  0.0;
	b_8[4] =  0.0;
	b_8[5] = -59238493.0 / 1068277825.0;
	b_8[6] = 181606767.0 / 758867731.0;
	b_8[7] = 561292985.0 / 797845732.0;
	b_8[8] = -1041891430.0 / 1371343529.0;
	b_8[9] = 760417239.0 / 1151165299.0;
	b_8[10] = 118820643.0 / 751138087.0;
	b_8[11] = -528747749.0 / 2220607170.0;
	b_8[12] =  0.25;
	// Seventh-order embedded solution
	double b_7[13];
	b_7[0] = 13451932.0 / 455176623.0;
	b_7[1] =  0.0;
	b_7[2] =  0.0;
	b_7[3] =  0.0;
	b_7[4] =  0.0;
	b_7[5] = -808719846.0 / 976000145.0;
	b_7[6] = 1757004468.0 / 5645159321.0;
	b_7[7] = 656045339.0 / 265891186.0;
	b_7[8] = -3867574721.0 / 1518517206.0;
	b_7[9] = 465885868.0 / 322736535.0;
	b_7[10] = 53011238.0 / 667516719.0;
	b_7[11] = 2.0 / 45.0;
	b_7[12] = 0.0;


	RK_Table rk_table = {
		.stages = 13,
		.p = 8,
		.q = 7,
		.c = c,
		.b_p = b_8,
		.b_q = b_7
	};

	return run_rk_prop(x, t, ode, total_prop_time, h, store_intermediate_states, store_intermediate_dxdt, rk_table, a, false);
}