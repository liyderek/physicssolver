#include "solver.h"

#include "ui.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_EQ_VARS 5
#define MAX_SOLVER_ITEMS 128
#define EPSILON 1e-12

#define PI_VAL 3.14159265358979323846
#define G_CONST 6.67e-11
#define K_COULOMB 9.0e9
#define EPS0_CONST 8.85e-12
#define MU0_CONST (4.0 * PI_VAL * 1e-7)
#define R_CONST 8.31
#define KB_CONST 1.38e-23
#define C_LIGHT 3.00e8
#define H_PLANCK 6.63e-34
#define B_WIEN 2.90e-3
#define SIGMA_SB 5.67e-8
#define M_ELECTRON 9.11e-31
#define LN2_VAL 0.6931471805599453

typedef bool (*SolveFn)(uint8_t target, const double values[MAX_EQ_VARS], double *result);

typedef struct {
    const char *category;
    const char *name;
    const char *formula;
    uint8_t var_count;
    const char *vars[MAX_EQ_VARS];
    SolveFn solve;
} SolverEquation;

static bool near_zero(double value) {
    return fabs(value) < EPSILON;
}

static bool solve_scaled_product3(uint8_t target, const double values[MAX_EQ_VARS], double scale, double *result) {
    if (target == 0U) {
        *result = scale * values[1] * values[2];
        return true;
    }

    if (target == 1U) {
        double denominator = scale * values[2];
        if (near_zero(denominator)) {
            return false;
        }
        *result = values[0] / denominator;
        return true;
    }

    if (target == 2U) {
        double denominator = scale * values[1];
        if (near_zero(denominator)) {
            return false;
        }
        *result = values[0] / denominator;
        return true;
    }

    return false;
}

static bool solve_scaled_square2(uint8_t target, const double values[MAX_EQ_VARS], double scale, double *result) {
    if (target == 0U) {
        *result = scale * values[1] * values[1];
        return true;
    }

    if (target == 1U) {
        double inside;

        if (near_zero(scale)) {
            return false;
        }

        inside = values[0] / scale;
        if (inside < 0.0) {
            return false;
        }

        *result = sqrt(inside);
        return true;
    }

    return false;
}

static bool solve_affine_mul4(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = values[1] + values[2] * values[3];
            return true;
        case 1:
            *result = values[0] - values[2] * values[3];
            return true;
        case 2:
            if (near_zero(values[3])) {
                return false;
            }
            *result = (values[0] - values[1]) / values[3];
            return true;
        case 3:
            if (near_zero(values[2])) {
                return false;
            }
            *result = (values[0] - values[1]) / values[2];
            return true;
        default:
            return false;
    }
}

static bool solve_rectangle_area(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_triangle_area(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 0.5, result);
}

static bool solve_circle_area(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_square2(target, values, PI_VAL, result);
}

static bool solve_circle_circumference(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        *result = 2.0 * PI_VAL * values[1];
        return true;
    }

    if (target == 1U) {
        *result = values[0] / (2.0 * PI_VAL);
        return true;
    }

    return false;
}

static bool solve_cylinder_volume(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;
    double inside;

    switch (target) {
        case 0:
            *result = PI_VAL * values[1] * values[1] * values[2];
            return true;
        case 1:
            denominator = PI_VAL * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            inside = values[0] / denominator;
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 2:
            denominator = PI_VAL * values[1] * values[1];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_sphere_volume(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        *result = (4.0 / 3.0) * PI_VAL * values[1] * values[1] * values[1];
        return true;
    }

    if (target == 1U) {
        double inside = values[0] * 3.0 / (4.0 * PI_VAL);
        if (inside < 0.0) {
            return false;
        }
        *result = pow(inside, 1.0 / 3.0);
        return true;
    }

    return false;
}

static bool solve_right_triangle(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inside;

    switch (target) {
        case 0:
            inside = values[2] * values[2] - values[1] * values[1];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 1:
            inside = values[2] * values[2] - values[0] * values[0];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 2:
            *result = sqrt(values[0] * values[0] + values[1] * values[1]);
            return true;
        default:
            return false;
    }
}

static bool solve_velocity_linear(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_affine_mul4(target, values, result);
}

static bool solve_velocity_squared(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inside;

    switch (target) {
        case 0:
            inside = values[1] * values[1] + 2.0 * values[2] * values[3];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 1:
            inside = values[0] * values[0] - 2.0 * values[2] * values[3];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 2:
            if (near_zero(values[3])) {
                return false;
            }
            *result = (values[0] * values[0] - values[1] * values[1]) / (2.0 * values[3]);
            return true;
        case 3:
            if (near_zero(values[2])) {
                return false;
            }
            *result = (values[0] * values[0] - values[1] * values[1]) / (2.0 * values[2]);
            return true;
        default:
            return false;
    }
}

static bool solve_newton_second(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_centripetal(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inside;

    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = (values[1] * values[1]) / values[2];
            return true;
        case 1:
            inside = values[0] * values[2];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = (values[1] * values[1]) / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_kinetic_energy(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inside;

    switch (target) {
        case 0:
            *result = 0.5 * values[1] * values[2] * values[2];
            return true;
        case 1:
            if (near_zero(values[2])) {
                return false;
            }
            *result = (2.0 * values[0]) / (values[2] * values[2]);
            return true;
        case 2:
            if (near_zero(values[1])) {
                return false;
            }
            inside = (2.0 * values[0]) / values[1];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        default:
            return false;
    }
}

static bool solve_work(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double cosine;
    double denominator;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * cos(values[3]);
            return true;
        case 1:
            denominator = values[2] * cos(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * cos(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            cosine = values[0] / denominator;
            if (cosine < -1.0 || cosine > 1.0) {
                return false;
            }
            *result = acos(cosine);
            return true;
        default:
            return false;
    }
}

static bool solve_momentum(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_density(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_pressure(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_fluid_pressure(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            *result = values[1] + values[2] * values[3] * values[4];
            return true;
        case 1:
            *result = values[0] - values[2] * values[3] * values[4];
            return true;
        case 2:
            denominator = values[3] * values[4];
            if (near_zero(denominator)) {
                return false;
            }
            *result = (values[0] - values[1]) / denominator;
            return true;
        case 3:
            denominator = values[2] * values[4];
            if (near_zero(denominator)) {
                return false;
            }
            *result = (values[0] - values[1]) / denominator;
            return true;
        case 4:
            denominator = values[2] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = (values[0] - values[1]) / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_buoyant(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * values[3];
            return true;
        case 1:
            denominator = values[2] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_continuity(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[1])) {
                return false;
            }
            *result = (values[2] * values[3]) / values[1];
            return true;
        case 1:
            if (near_zero(values[0])) {
                return false;
            }
            *result = (values[2] * values[3]) / values[0];
            return true;
        case 2:
            if (near_zero(values[3])) {
                return false;
            }
            *result = (values[0] * values[1]) / values[3];
            return true;
        case 3:
            if (near_zero(values[2])) {
                return false;
            }
            *result = (values[0] * values[1]) / values[2];
            return true;
        default:
            return false;
    }
}

static bool solve_omega_linear(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_affine_mul4(target, values, result);
}

static bool solve_torque(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double sine;
    double denominator;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * sin(values[3]);
            return true;
        case 1:
            denominator = values[2] * sin(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * sin(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            sine = values[0] / denominator;
            if (sine < -1.0 || sine > 1.0) {
                return false;
            }
            *result = asin(sine);
            return true;
        default:
            return false;
    }
}

static bool solve_rotational_ke(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_kinetic_energy(target, values, result);
}

static bool solve_angular_momentum(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_period_frequency(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        if (near_zero(values[1])) {
            return false;
        }
        *result = 1.0 / values[1];
        return true;
    }

    if (target == 1U) {
        if (near_zero(values[0])) {
            return false;
        }
        *result = 1.0 / values[0];
        return true;
    }

    return false;
}

static bool solve_spring_period(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double ratio;

    switch (target) {
        case 0:
            if (values[2] <= 0.0 || values[1] < 0.0) {
                return false;
            }
            *result = 2.0 * PI_VAL * sqrt(values[1] / values[2]);
            return true;
        case 1:
            ratio = values[0] / (2.0 * PI_VAL);
            *result = values[2] * ratio * ratio;
            return true;
        case 2:
            ratio = values[0] / (2.0 * PI_VAL);
            if (near_zero(ratio)) {
                return false;
            }
            *result = values[1] / (ratio * ratio);
            return true;
        default:
            return false;
    }
}

static bool solve_pendulum_period(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double ratio;

    switch (target) {
        case 0:
            if (values[2] <= 0.0 || values[1] < 0.0) {
                return false;
            }
            *result = 2.0 * PI_VAL * sqrt(values[1] / values[2]);
            return true;
        case 1:
            ratio = values[0] / (2.0 * PI_VAL);
            *result = values[2] * ratio * ratio;
            return true;
        case 2:
            ratio = values[0] / (2.0 * PI_VAL);
            if (near_zero(ratio)) {
                return false;
            }
            *result = values[1] / (ratio * ratio);
            return true;
        default:
            return false;
    }
}

static bool solve_coulomb_force(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;
    double inside;

    switch (target) {
        case 0:
            if (near_zero(values[3])) {
                return false;
            }
            *result = K_COULOMB * fabs(values[1] * values[2]) / (values[3] * values[3]);
            return true;
        case 1:
            denominator = K_COULOMB * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = (values[0] * values[3] * values[3]) / denominator;
            return true;
        case 2:
            denominator = K_COULOMB * values[1];
            if (near_zero(denominator)) {
                return false;
            }
            *result = (values[0] * values[3] * values[3]) / denominator;
            return true;
        case 3:
            if (values[0] <= 0.0) {
                return false;
            }
            inside = K_COULOMB * fabs(values[1] * values[2]) / values[0];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        default:
            return false;
    }
}

static bool solve_electric_field(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_potential_energy(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            if (near_zero(values[3])) {
                return false;
            }
            *result = K_COULOMB * values[1] * values[2] / values[3];
            return true;
        case 1:
            denominator = K_COULOMB * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[3] / denominator;
            return true;
        case 2:
            denominator = K_COULOMB * values[1];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[3] / denominator;
            return true;
        case 3:
            if (near_zero(values[0])) {
                return false;
            }
            *result = K_COULOMB * values[1] * values[2] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_capacitance(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_parallel_plate(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            if (near_zero(values[3])) {
                return false;
            }
            *result = values[1] * EPS0_CONST * values[2] / values[3];
            return true;
        case 1:
            denominator = EPS0_CONST * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[3] / denominator;
            return true;
        case 2:
            denominator = values[1] * EPS0_CONST;
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[3] / denominator;
            return true;
        case 3:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] * EPS0_CONST * values[2] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_current(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_resistance(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[3])) {
                return false;
            }
            *result = values[1] * values[2] / values[3];
            return true;
        case 1:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[0] * values[3] / values[2];
            return true;
        case 2:
            if (near_zero(values[1])) {
                return false;
            }
            *result = values[0] * values[3] / values[1];
            return true;
        case 3:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] * values[2] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_power_iv(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_ohms_law(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_rc_tau(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_wire_field(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = MU0_CONST * values[1] / (2.0 * PI_VAL * values[2]);
            return true;
        case 1:
            *result = (2.0 * PI_VAL * values[2] * values[0]) / MU0_CONST;
            return true;
        case 2:
            denominator = 2.0 * PI_VAL * values[0];
            if (near_zero(denominator)) {
                return false;
            }
            *result = MU0_CONST * values[1] / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_charge_magnetic_force(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;
    double sine;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * values[3] * sin(values[4]);
            return true;
        case 1:
            denominator = values[2] * values[3] * sin(values[4]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * values[3] * sin(values[4]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2] * sin(values[4]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 4:
            denominator = values[1] * values[2] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            sine = values[0] / denominator;
            if (sine < -1.0 || sine > 1.0) {
                return false;
            }
            *result = asin(sine);
            return true;
        default:
            return false;
    }
}

static bool solve_flux(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;
    double cosine;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * cos(values[3]);
            return true;
        case 1:
            denominator = values[2] * cos(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * cos(values[3]);
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            cosine = values[0] / denominator;
            if (cosine < -1.0 || cosine > 1.0) {
                return false;
            }
            *result = acos(cosine);
            return true;
        default:
            return false;
    }
}

static bool solve_faraday(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = fabs(values[1]) / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = fabs(values[1]) / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_motional_emf(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    return solve_scaled_product3(target, values, 1.0, result);
}

static bool solve_ideal_gas(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[1])) {
                return false;
            }
            *result = values[2] * R_CONST * values[3] / values[1];
            return true;
        case 1:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[2] * R_CONST * values[3] / values[0];
            return true;
        case 2:
            if (near_zero(values[3])) {
                return false;
            }
            *result = values[0] * values[1] / (R_CONST * values[3]);
            return true;
        case 3:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[0] * values[1] / (R_CONST * values[2]);
            return true;
        default:
            return false;
    }
}

static bool solve_internal_energy(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = 1.5 * values[1] * R_CONST * values[2];
            return true;
        case 1:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[0] / (1.5 * R_CONST * values[2]);
            return true;
        case 2:
            if (near_zero(values[1])) {
                return false;
            }
            *result = values[0] / (1.5 * R_CONST * values[1]);
            return true;
        default:
            return false;
    }
}

static bool solve_heat_transfer(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            if (near_zero(values[4])) {
                return false;
            }
            *result = values[1] * values[2] * values[3] / values[4];
            return true;
        case 1:
            denominator = values[2] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[4] / denominator;
            return true;
        case 2:
            denominator = values[1] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[4] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * values[4] / denominator;
            return true;
        case 4:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] * values[2] * values[3] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_first_law(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = values[1] + values[2];
            return true;
        case 1:
            *result = values[0] - values[2];
            return true;
        case 2:
            *result = values[0] - values[1];
            return true;
        default:
            return false;
    }
}

static bool solve_specific_heat(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double denominator;

    switch (target) {
        case 0:
            *result = values[1] * values[2] * values[3];
            return true;
        case 1:
            denominator = values[2] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 2:
            denominator = values[1] * values[3];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        case 3:
            denominator = values[1] * values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_particle_kinetic(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        *result = 1.5 * KB_CONST * values[1];
        return true;
    }

    if (target == 1U) {
        *result = values[0] / (1.5 * KB_CONST);
        return true;
    }

    return false;
}

static bool solve_wave_speed(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = values[1] / values[2];
            return true;
        case 1:
            *result = values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_refractive_index(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        if (near_zero(values[1])) {
            return false;
        }
        *result = C_LIGHT / values[1];
        return true;
    }

    if (target == 1U) {
        if (near_zero(values[0])) {
            return false;
        }
        *result = C_LIGHT / values[0];
        return true;
    }

    return false;
}

static bool solve_lens(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inverse;

    switch (target) {
        case 0:
            if (near_zero(values[2]) || near_zero(values[1])) {
                return false;
            }
            inverse = 1.0 / values[2] - 1.0 / values[1];
            if (near_zero(inverse)) {
                return false;
            }
            *result = 1.0 / inverse;
            return true;
        case 1:
            if (near_zero(values[2]) || near_zero(values[0])) {
                return false;
            }
            inverse = 1.0 / values[2] - 1.0 / values[0];
            if (near_zero(inverse)) {
                return false;
            }
            *result = 1.0 / inverse;
            return true;
        case 2:
            if (near_zero(values[0] + values[1])) {
                return false;
            }
            *result = values[0] * values[1] / (values[0] + values[1]);
            return true;
        default:
            return false;
    }
}

static bool solve_magnification(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            *result = -values[1] / values[2];
            return true;
        case 1:
            *result = -values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = -values[1] / values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_diffraction(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double sine;
    double denominator;

    switch (target) {
        case 0:
            sine = sin(values[1]);
            if (near_zero(sine)) {
                return false;
            }
            *result = values[2] * values[3] / sine;
            return true;
        case 1:
            if (near_zero(values[0])) {
                return false;
            }
            sine = values[2] * values[3] / values[0];
            if (sine < -1.0 || sine > 1.0) {
                return false;
            }
            *result = asin(sine);
            return true;
        case 2:
            if (near_zero(values[3])) {
                return false;
            }
            *result = values[0] * sin(values[1]) / values[3];
            return true;
        case 3:
            denominator = values[2];
            if (near_zero(denominator)) {
                return false;
            }
            *result = values[0] * sin(values[1]) / denominator;
            return true;
        default:
            return false;
    }
}

static bool solve_string_speed(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    double inside;

    switch (target) {
        case 0:
            if (near_zero(values[2])) {
                return false;
            }
            inside = values[1] / values[2];
            if (inside < 0.0) {
                return false;
            }
            *result = sqrt(inside);
            return true;
        case 1:
            *result = values[0] * values[0] * values[2];
            return true;
        case 2:
            if (near_zero(values[0])) {
                return false;
            }
            *result = values[1] / (values[0] * values[0]);
            return true;
        default:
            return false;
    }
}

static bool solve_beat_frequency(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = fabs(values[1] - values[2]);
            return true;
        case 1:
            *result = values[0] + values[2];
            return true;
        case 2:
            *result = values[1] - values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_photon_energy(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        *result = H_PLANCK * values[1];
        return true;
    }

    if (near_zero(H_PLANCK)) {
        return false;
    }

    *result = values[0] / H_PLANCK;
    return true;
}

static bool solve_debroglie(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        if (near_zero(values[1])) {
            return false;
        }
        *result = H_PLANCK / values[1];
        return true;
    }

    if (target == 1U) {
        if (near_zero(values[0])) {
            return false;
        }
        *result = H_PLANCK / values[0];
        return true;
    }

    return false;
}

static bool solve_wien_peak(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        if (near_zero(values[1])) {
            return false;
        }
        *result = B_WIEN / values[1];
        return true;
    }

    if (target == 1U) {
        if (near_zero(values[0])) {
            return false;
        }
        *result = B_WIEN / values[0];
        return true;
    }

    return false;
}

static bool solve_blackbody_power(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = values[1] * SIGMA_SB * pow(values[2], 4.0);
            return true;
        case 1:
            if (near_zero(SIGMA_SB) || near_zero(pow(values[2], 4.0))) {
                return false;
            }
            *result = values[0] / (SIGMA_SB * pow(values[2], 4.0));
            return true;
        case 2:
            if (near_zero(values[1])) {
                return false;
            }
            *result = pow(values[0] / (values[1] * SIGMA_SB), 0.25);
            return true;
        default:
            return false;
    }
}

static bool solve_photoelectric(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = H_PLANCK * values[1] - values[2];
            return true;
        case 1:
            *result = (values[0] + values[2]) / H_PLANCK;
            return true;
        case 2:
            *result = H_PLANCK * values[1] - values[0];
            return true;
        default:
            return false;
    }
}

static bool solve_mass_energy(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        *result = values[1] * C_LIGHT * C_LIGHT;
        return true;
    }

    if (target == 1U) {
        *result = values[0] / (C_LIGHT * C_LIGHT);
        return true;
    }

    return false;
}

static bool solve_decay(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    switch (target) {
        case 0:
            *result = values[1] * exp(-values[2] * values[3]);
            return true;
        case 1:
            *result = values[0] * exp(values[2] * values[3]);
            return true;
        case 2:
            if (values[0] <= 0.0 || values[1] <= 0.0 || near_zero(values[3])) {
                return false;
            }
            *result = -log(values[0] / values[1]) / values[3];
            return true;
        case 3:
            if (values[0] <= 0.0 || values[1] <= 0.0 || near_zero(values[2])) {
                return false;
            }
            *result = -log(values[0] / values[1]) / values[2];
            return true;
        default:
            return false;
    }
}

static bool solve_half_life(uint8_t target, const double values[MAX_EQ_VARS], double *result) {
    if (target == 0U) {
        if (near_zero(values[1])) {
            return false;
        }
        *result = LN2_VAL / values[1];
        return true;
    }

    if (target == 1U) {
        if (near_zero(values[0])) {
            return false;
        }
        *result = LN2_VAL / values[0];
        return true;
    }

    return false;
}

static const char *const solver_categories[] = {
    "Geometry and Trigonometry",
    "Mechanics and Fluids",
    "Electricity and Magnetism",
    "Thermal Physics",
    "Waves and Optics",
    "Modern Physics"
};

static const SolverEquation solver_table[] = {
    {"Geometry and Trigonometry", "Rectangle Area", "A = b*h", 3, {"A", "b", "h"}, solve_rectangle_area},
    {"Geometry and Trigonometry", "Triangle Area", "A = 0.5*b*h", 3, {"A", "b", "h"}, solve_triangle_area},
    {"Geometry and Trigonometry", "Circle Area", "A = pi*r^2", 2, {"A", "r"}, solve_circle_area},
    {"Geometry and Trigonometry", "Circle Circumference", "C = 2*pi*r", 2, {"C", "r"}, solve_circle_circumference},
    {"Geometry and Trigonometry", "Cylinder Volume", "V = pi*r^2*l", 3, {"V", "r", "l"}, solve_cylinder_volume},
    {"Geometry and Trigonometry", "Sphere Volume", "V = (4/3)*pi*r^3", 2, {"V", "r"}, solve_sphere_volume},
    {"Geometry and Trigonometry", "Right Triangle", "a^2 + b^2 = c^2", 3, {"a", "b", "c"}, solve_right_triangle},

    {"Mechanics and Fluids", "Linear Velocity", "v = v0 + a*t", 4, {"v", "v0", "a", "t"}, solve_velocity_linear},
    {"Mechanics and Fluids", "Kinematic Relation", "v^2 = v0^2 + 2*a*Dx", 4, {"v", "v0", "a", "Dx"}, solve_velocity_squared},
    {"Mechanics and Fluids", "Newton's 2nd Law", "F = m*a", 3, {"F", "m", "a"}, solve_newton_second},
    {"Mechanics and Fluids", "Centripetal Acceleration", "a_c = v^2/r", 3, {"a_c", "v", "r"}, solve_centripetal},
    {"Mechanics and Fluids", "Kinetic Energy", "K = 0.5*m*v^2", 3, {"K", "m", "v"}, solve_kinetic_energy},
    {"Mechanics and Fluids", "Work", "W = F*d*cos(theta)", 4, {"W", "F", "d", "theta(rad)"}, solve_work},
    {"Mechanics and Fluids", "Momentum", "p = m*v", 3, {"p", "m", "v"}, solve_momentum},
    {"Mechanics and Fluids", "Density", "rho = m/V", 3, {"rho", "m", "V"}, solve_density},
    {"Mechanics and Fluids", "Pressure", "P = F/A", 3, {"P", "F", "A"}, solve_pressure},
    {"Mechanics and Fluids", "Hydrostatic Pressure", "P = P0 + rho*g*h", 5, {"P", "P0", "rho", "g", "h"}, solve_fluid_pressure},
    {"Mechanics and Fluids", "Buoyant Force", "F_b = rho*V*g", 4, {"F_b", "rho", "V", "g"}, solve_buoyant},
    {"Mechanics and Fluids", "Continuity Equation", "A1*v1 = A2*v2", 4, {"A1", "v1", "A2", "v2"}, solve_continuity},
    {"Mechanics and Fluids", "Angular Speed", "omega = omega0 + alpha*t", 4, {"omega", "omega0", "alpha", "t"}, solve_omega_linear},
    {"Mechanics and Fluids", "Torque", "tau = r*F*sin(theta)", 4, {"tau", "r", "F", "theta(rad)"}, solve_torque},
    {"Mechanics and Fluids", "Rotational Kinetic Energy", "K = 0.5*I*omega^2", 3, {"K", "I", "omega"}, solve_rotational_ke},
    {"Mechanics and Fluids", "Angular Momentum", "L = I*omega", 3, {"L", "I", "omega"}, solve_angular_momentum},
    {"Mechanics and Fluids", "Period/Frequency", "T = 1/f", 2, {"T", "f"}, solve_period_frequency},
    {"Mechanics and Fluids", "Mass-Spring Period", "T_s = 2*pi*sqrt(m/k)", 3, {"T_s", "m", "k"}, solve_spring_period},
    {"Mechanics and Fluids", "Pendulum Period", "T_p = 2*pi*sqrt(l/g)", 3, {"T_p", "l", "g"}, solve_pendulum_period},

    {"Electricity and Magnetism", "Coulomb Force", "F = k*|q1*q2|/r^2", 4, {"F", "q1", "q2", "r"}, solve_coulomb_force},
    {"Electricity and Magnetism", "Electric Field", "E = F/q", 3, {"E", "F", "q"}, solve_electric_field},
    {"Electricity and Magnetism", "Electric Potential Energy", "U = k*q1*q2/r", 4, {"U", "q1", "q2", "r"}, solve_potential_energy},
    {"Electricity and Magnetism", "Capacitance", "C = Q/DeltaV", 3, {"C", "Q", "DeltaV"}, solve_capacitance},
    {"Electricity and Magnetism", "Parallel Plate Capacitance", "C = kappa*eps0*A/d", 4, {"C", "kappa", "A", "d"}, solve_parallel_plate},
    {"Electricity and Magnetism", "Current", "I = Deltaq/Deltat", 3, {"I", "Deltaq", "Deltat"}, solve_current},
    {"Electricity and Magnetism", "Resistance", "R = rho*l/A", 4, {"R", "rho", "l", "A"}, solve_resistance},
    {"Electricity and Magnetism", "Power", "P = I*DeltaV", 3, {"P", "I", "DeltaV"}, solve_power_iv},
    {"Electricity and Magnetism", "Ohm's Law", "I = DeltaV/R", 3, {"I", "DeltaV", "R"}, solve_ohms_law},
    {"Electricity and Magnetism", "RC Time Constant", "tau = R*C", 3, {"tau", "R", "C"}, solve_rc_tau},
    {"Electricity and Magnetism", "Field from Wire", "B = mu0*I/(2*pi*r)", 3, {"B", "I", "r"}, solve_wire_field},
    {"Electricity and Magnetism", "Magnetic Force on Charge", "F_B = q*v*B*sin(theta)", 5, {"F_B", "q", "v", "B", "theta(rad)"}, solve_charge_magnetic_force},
    {"Electricity and Magnetism", "Magnetic Flux", "Phi = B*A*cos(theta)", 4, {"Phi", "B", "A", "theta(rad)"}, solve_flux},
    {"Electricity and Magnetism", "Faraday's Law", "emf = |DeltaPhi|/Deltat", 3, {"emf", "DeltaPhi", "Deltat"}, solve_faraday},
    {"Electricity and Magnetism", "Motional emf", "emf = B*l*v", 4, {"emf", "B", "l", "v"}, solve_motional_emf},

    {"Thermal Physics", "Ideal Gas Law", "P*V = n*R*T", 4, {"P", "V", "n", "T"}, solve_ideal_gas},
    {"Thermal Physics", "Internal Energy", "U = 1.5*n*R*T", 3, {"U", "n", "T"}, solve_internal_energy},
    {"Thermal Physics", "Conduction Rate", "Qdot = k*A*DeltaT/L", 5, {"Qdot", "k", "A", "DeltaT", "L"}, solve_heat_transfer},
    {"Thermal Physics", "First Law", "DeltaU = Q + W", 3, {"DeltaU", "Q", "W"}, solve_first_law},
    {"Thermal Physics", "Specific Heat", "Q = m*c*DeltaT", 4, {"Q", "m", "c", "DeltaT"}, solve_specific_heat},
    {"Thermal Physics", "Particle Kinetic Energy", "K_avg = 1.5*k_B*T", 2, {"K_avg", "T"}, solve_particle_kinetic},

    {"Waves and Optics", "Wave Speed", "lambda = v/f", 3, {"lambda", "v", "f"}, solve_wave_speed},
    {"Waves and Optics", "Index of Refraction", "n = c/v", 2, {"n", "v"}, solve_refractive_index},
    {"Waves and Optics", "Thin Lens/Mirror", "1/si + 1/so = 1/f", 3, {"si", "so", "f"}, solve_lens},
    {"Waves and Optics", "Magnification", "M = -si/so", 3, {"M", "si", "so"}, solve_magnification},
    {"Waves and Optics", "Diffraction", "d*sin(theta) = m*lambda", 4, {"d", "theta(rad)", "m", "lambda"}, solve_diffraction},
    {"Waves and Optics", "String Wave Speed", "v = sqrt(F_T/mu)", 3, {"v", "F_T", "mu"}, solve_string_speed},
    {"Waves and Optics", "Beat Frequency", "f_beat = |f1-f2|", 3, {"f_beat", "f1", "f2"}, solve_beat_frequency},

    {"Modern Physics", "Photon Energy", "E = h*f", 2, {"E", "f"}, solve_photon_energy},
    {"Modern Physics", "de Broglie Wavelength", "lambda = h/p", 2, {"lambda", "p"}, solve_debroglie},
    {"Modern Physics", "Wien's Law", "lambda_max = b/T", 2, {"lambda_max", "T"}, solve_wien_peak},
    {"Modern Physics", "Stefan-Boltzmann", "P = A*sigma*T^4", 3, {"P", "A", "T"}, solve_blackbody_power},
    {"Modern Physics", "Photoelectric Effect", "K_max = h*f - phi", 3, {"K_max", "f", "phi"}, solve_photoelectric},
    {"Modern Physics", "Mass-Energy", "E = m*c^2", 2, {"E", "m"}, solve_mass_energy},
    {"Modern Physics", "Exponential Decay", "N = N0*e^(-lambda*t)", 4, {"N", "N0", "lambda", "t"}, solve_decay},
    {"Modern Physics", "Half-Life Relation", "lambda = ln(2)/t_half", 2, {"lambda", "t_half"}, solve_half_life}
};

static bool variable_is_angle(const char *name) {
    return strstr(name, "theta") != NULL;
}

static void solve_one_equation(const SolverEquation *equation) {
    char line[96];
    char target_labels[MAX_EQ_VARS][24];
    const char *target_items[MAX_EQ_VARS];
    double values[MAX_EQ_VARS] = {0.0, 0.0, 0.0, 0.0, 0.0};
    bool cancelled = false;
    double result;
    uint8_t i;
    int target_choice;

    ui_clear();
    ui_println(equation->name);
    ui_println(equation->formula);
    ui_println("Angles are radians.");

    for (i = 0U; i < equation->var_count; i++) {
        snprintf(target_labels[i], sizeof(target_labels[i]), "Solve %s", equation->vars[i]);
        target_items[i] = target_labels[i];
    }

    target_choice = ui_select_from_items("Choose unknown", target_items, equation->var_count);
    if (target_choice < 0) {
        return;
    }

    for (i = 0U; i < equation->var_count; i++) {
        if ((int)i == target_choice) {
            continue;
        }

        snprintf(line, sizeof(line), "%s (q-cancel): ", equation->vars[i]);
        values[i] = ui_prompt_double(line, &cancelled);
        if (cancelled) {
            return;
        }
    }

    if (!equation->solve((uint8_t)target_choice, values, &result)) {
        ui_clear();
        ui_println("Could not solve.");
        ui_println("Check values/domain.");
        ui_wait_for_key();
        return;
    }

    ui_clear();
    ui_println(equation->name);
    snprintf(line, sizeof(line), "%s = %.10g", equation->vars[target_choice], result);
    ui_println(line);

    if (variable_is_angle(equation->vars[target_choice])) {
        snprintf(line, sizeof(line), "= %.10g deg", result * 180.0 / PI_VAL);
        ui_println(line);
    }

    ui_wait_for_key();
}

void solver_run(void) {
    const size_t category_count = sizeof(solver_categories) / sizeof(solver_categories[0]);
    const size_t equation_count = sizeof(solver_table) / sizeof(solver_table[0]);
    const char *items[MAX_SOLVER_ITEMS];
    size_t index_map[MAX_SOLVER_ITEMS];

    while (true) {
        int category_choice;
        size_t i;
        size_t matched_count = 0;

        category_choice = ui_select_from_items("Solver Categories", solver_categories, category_count);
        if (category_choice < 0) {
            return;
        }

        for (i = 0; i < equation_count; i++) {
            if (strcmp(solver_table[i].category, solver_categories[category_choice]) == 0) {
                if (matched_count < MAX_SOLVER_ITEMS) {
                    items[matched_count] = solver_table[i].name;
                    index_map[matched_count] = i;
                    matched_count++;
                }
            }
        }

        if (matched_count == 0U) {
            ui_clear();
            ui_println("No solver equations.");
            ui_wait_for_key();
            continue;
        }

        while (true) {
            int equation_choice = ui_select_from_items(solver_categories[category_choice], items, matched_count);
            if (equation_choice < 0) {
                break;
            }

            solve_one_equation(&solver_table[index_map[equation_choice]]);
        }
    }
}
