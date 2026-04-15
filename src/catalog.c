#include "catalog.h"

#include "ui.h"

#include <stdio.h>
#include <string.h>

#define MAX_ITEMS 196

typedef struct {
    const char *category;
    const char *name;
    const char *formula;
} EquationInfo;

typedef struct {
    const char *category;
    const char *name;
    const char *value;
} ConstantInfo;

static const char *const equation_categories[] = {
    "Geometry and Trigonometry",
    "Mechanics and Fluids",
    "Electricity and Magnetism",
    "Thermal Physics",
    "Waves, Sound, and Optics",
    "Modern Physics"
};

static const EquationInfo equation_table[] = {
    {"Geometry and Trigonometry", "Rectangle Area", "A = b*h"},
    {"Geometry and Trigonometry", "Triangle Area", "A = 0.5*b*h"},
    {"Geometry and Trigonometry", "Circle Area", "A = pi*r^2"},
    {"Geometry and Trigonometry", "Circle Circumference", "C = 2*pi*r"},
    {"Geometry and Trigonometry", "Arc Length", "s = r*theta"},
    {"Geometry and Trigonometry", "Rectangular Solid Volume", "V = l*w*h"},
    {"Geometry and Trigonometry", "Cylinder Volume", "V = pi*r^2*l"},
    {"Geometry and Trigonometry", "Cylinder Surface Area", "S = 2*pi*r*l + 2*pi*r^2"},
    {"Geometry and Trigonometry", "Sphere Volume", "V = (4/3)*pi*r^3"},
    {"Geometry and Trigonometry", "Sphere Surface Area", "S = 4*pi*r^2"},
    {"Geometry and Trigonometry", "Right Triangle", "a^2 + b^2 = c^2"},
    {"Geometry and Trigonometry", "Sine", "sin(theta) = a/c"},
    {"Geometry and Trigonometry", "Cosine", "cos(theta) = b/c"},
    {"Geometry and Trigonometry", "Tangent", "tan(theta) = a/b"},

    {"Mechanics and Fluids", "Linear Velocity", "v = v0 + a*t"},
    {"Mechanics and Fluids", "Linear Position", "x = x0 + v0*t + 0.5*a*t^2"},
    {"Mechanics and Fluids", "Kinematic Relation", "v^2 = v0^2 + 2*a*(x-x0)"},
    {"Mechanics and Fluids", "Center of Mass Position", "x_cm = sum(m_i*x_i) / sum(m_i)"},
    {"Mechanics and Fluids", "System Acceleration", "a_sys = F_net / m_sys"},
    {"Mechanics and Fluids", "Gravitational Force", "|Fg| = G*m1*m2/r^2"},
    {"Mechanics and Fluids", "Friction Limit", "|Ff| <= mu*|Fn|"},
    {"Mechanics and Fluids", "Hooke's Law", "Fs = -k*dx"},
    {"Mechanics and Fluids", "Centripetal Acceleration", "a_c = v^2/r"},
    {"Mechanics and Fluids", "Kinetic Energy", "K = 0.5*m*v^2"},
    {"Mechanics and Fluids", "Work", "W = F*d*cos(theta)"},
    {"Mechanics and Fluids", "Work-Energy Theorem", "DeltaK = sum(W_i) = sum(F_i*d_i)"},
    {"Mechanics and Fluids", "Spring Potential", "DeltaU_s = 0.5*k*(dx)^2"},
    {"Mechanics and Fluids", "Gravitational Potential", "U_G = -G*m1*m2/r"},
    {"Mechanics and Fluids", "Gravitational Potential Change", "DeltaU_g = m*g*Deltay"},
    {"Mechanics and Fluids", "Average Power", "P_avg = W/Deltat = DeltaE/Deltat"},
    {"Mechanics and Fluids", "Instantaneous Power", "P_inst = F*v*cos(theta)"},
    {"Mechanics and Fluids", "Momentum", "p = m*v"},
    {"Mechanics and Fluids", "Net Force", "F_net = Deltap/Deltat = m*Delta v/Deltat = m*a"},
    {"Mechanics and Fluids", "Impulse", "J = F_avg*Deltat = Deltap"},
    {"Mechanics and Fluids", "Center of Mass Velocity", "v_cm = sum(p_i)/sum(m_i)"},
    {"Mechanics and Fluids", "Angular Speed", "omega = omega0 + alpha*t"},
    {"Mechanics and Fluids", "Angular Position", "theta = theta0 + omega0*t + 0.5*alpha*t^2"},
    {"Mechanics and Fluids", "Angular Kinematics", "omega^2 = omega0^2 + 2*alpha*(theta-theta0)"},
    {"Mechanics and Fluids", "Tangential Speed", "v = r*omega"},
    {"Mechanics and Fluids", "Tangential Acceleration", "a_t = r*alpha"},
    {"Mechanics and Fluids", "Torque", "tau = r*F*sin(theta)"},
    {"Mechanics and Fluids", "Rotational Inertia", "I = sum(m_i*r_i^2)"},
    {"Mechanics and Fluids", "Parallel Axis", "I' = I_cm + M*d^2"},
    {"Mechanics and Fluids", "Angular Acceleration", "alpha_sys = tau_net/I_sys"},
    {"Mechanics and Fluids", "Rotational Kinetic Energy", "K = 0.5*I*omega^2"},
    {"Mechanics and Fluids", "Rotational Work", "W = tau*Delta theta"},
    {"Mechanics and Fluids", "Angular Momentum", "L = I*omega"},
    {"Mechanics and Fluids", "Particle Angular Momentum", "L = r*m*v*sin(theta)"},
    {"Mechanics and Fluids", "Angular Impulse", "DeltaL = tau*Deltat"},
    {"Mechanics and Fluids", "CM Angular Displacement", "Delta x_cm = r*Delta theta"},
    {"Mechanics and Fluids", "Period and Frequency", "T = 1/f"},
    {"Mechanics and Fluids", "Mass-Spring Period", "T_s = 2*pi*sqrt(m/k)"},
    {"Mechanics and Fluids", "Pendulum Period", "T_p = 2*pi*sqrt(l/g)"},
    {"Mechanics and Fluids", "SHM Position Cos", "x = A*cos(2*pi*f*t)"},
    {"Mechanics and Fluids", "SHM Position Sin", "x = A*sin(2*pi*f*t)"},
    {"Mechanics and Fluids", "Density", "rho = m/V"},
    {"Mechanics and Fluids", "Pressure", "P = F_perp/A"},
    {"Mechanics and Fluids", "Hydrostatic Pressure", "P = P0 + rho*g*h"},
    {"Mechanics and Fluids", "Gauge Pressure", "P_gauge = rho*g*h"},
    {"Mechanics and Fluids", "Buoyant Force", "F_b = rho*V*g"},
    {"Mechanics and Fluids", "Continuity Equation", "A1*v1 = A2*v2"},
    {"Mechanics and Fluids", "Bernoulli Equation", "P1 + rho*g*y1 + 0.5*rho*v1^2 = P2 + rho*g*y2 + 0.5*rho*v2^2"},

    {"Electricity and Magnetism", "Coulomb Force", "|Fe| = (1/(4*pi*eps0))*|q1*q2|/r^2 = k*|q1*q2|/r^2"},
    {"Electricity and Magnetism", "Electric Field", "E = Fe/q"},
    {"Electricity and Magnetism", "Point Charge Field", "|E| = (1/(4*pi*eps0))*|q|/r^2 = k*|q|/r^2"},
    {"Electricity and Magnetism", "Electric Potential Energy", "U_E = (1/(4*pi*eps0))*q1*q2/r = k*q1*q2/r"},
    {"Electricity and Magnetism", "Potential Energy Change", "DeltaU_E = q*DeltaV"},
    {"Electricity and Magnetism", "Electric Potential (many charges)", "V = (1/(4*pi*eps0))*sum(q_i/r_i)"},
    {"Electricity and Magnetism", "Field from Potential Gradient", "|E| = |DeltaV|/|Deltar|"},
    {"Electricity and Magnetism", "Capacitance", "C = Q/DeltaV"},
    {"Electricity and Magnetism", "Parallel Plate Capacitance", "C = kappa*eps0*A/d"},
    {"Electricity and Magnetism", "Field in Capacitor", "E_c = Q/(kappa*eps0*A)"},
    {"Electricity and Magnetism", "Capacitor Energy", "U_c = 0.5*Q*DeltaV"},
    {"Electricity and Magnetism", "Current", "I = Deltaq/Deltat"},
    {"Electricity and Magnetism", "Resistance", "R = rho*l/A"},
    {"Electricity and Magnetism", "Electric Power", "P = I*DeltaV"},
    {"Electricity and Magnetism", "Ohm's Law", "I = DeltaV/R"},
    {"Electricity and Magnetism", "Resistors in Series", "R_eq,s = sum(R_i)"},
    {"Electricity and Magnetism", "Resistors in Parallel", "1/R_eq,p = sum(1/R_i)"},
    {"Electricity and Magnetism", "Capacitors in Series", "1/C_eq,s = sum(1/C_i)"},
    {"Electricity and Magnetism", "Capacitors in Parallel", "C_eq,p = sum(C_i)"},
    {"Electricity and Magnetism", "RC Time Constant", "tau = R_eq*C_eq"},
    {"Electricity and Magnetism", "Magnetic Force on Charge", "F_B = q*v*B*sin(theta)"},
    {"Electricity and Magnetism", "Field from Wire", "B = mu0*I/(2*pi*r)"},
    {"Electricity and Magnetism", "Magnetic Force on Wire", "F_B = I*l*B*sin(theta)"},
    {"Electricity and Magnetism", "Magnetic Flux", "Phi_B = B*A*cos(theta)"},
    {"Electricity and Magnetism", "Faraday's Law (magnitude)", "|emf| = |DeltaPhi_B/Deltat|"},
    {"Electricity and Magnetism", "Motional emf", "emf = B*l*v"},

    {"Thermal Physics", "Pressure", "P = F_perp/A"},
    {"Thermal Physics", "Particle Kinetic Energy", "K_avg = (3/2)*k_B*T = (1/2)*m*v_rms^2"},
    {"Thermal Physics", "Conduction Rate", "Q/Deltat = k*A*DeltaT/L"},
    {"Thermal Physics", "Ideal Gas Law", "P*V = n*R*T = N*k_B*T"},
    {"Thermal Physics", "Internal Energy", "U = (3/2)*n*R*T = (3/2)*N*k_B*T"},
    {"Thermal Physics", "Work by Gas", "W = -P*DeltaV"},
    {"Thermal Physics", "First Law", "DeltaU = Q + W"},
    {"Thermal Physics", "Specific Heat", "Q = m*c*DeltaT"},

    {"Waves, Sound, and Optics", "Wave Speed", "lambda = v/f"},
    {"Waves, Sound, and Optics", "Index of Refraction", "n = c/v"},
    {"Waves, Sound, and Optics", "Snell's Law", "n1*sin(theta1) = n2*sin(theta2)"},
    {"Waves, Sound, and Optics", "Thin Lens / Mirror", "1/si + 1/so = 1/f"},
    {"Waves, Sound, and Optics", "Magnification", "|M| = |h_i/h_o| = |s_i/s_o|"},
    {"Waves, Sound, and Optics", "Grating Path Difference", "DeltaD = m*lambda"},
    {"Waves, Sound, and Optics", "Path Difference", "DeltaD = a*sin(theta)"},
    {"Waves, Sound, and Optics", "Single Slit Minima", "a*(y_min/L) ~= m*lambda"},
    {"Waves, Sound, and Optics", "Double Slit Difference", "DeltaD = d*sin(theta)"},
    {"Waves, Sound, and Optics", "Double Slit Maxima", "d*(y_max/L) ~= m*lambda"},
    {"Waves, Sound, and Optics", "String Wave Speed", "v_string = sqrt(F_T/(m/l))"},
    {"Waves, Sound, and Optics", "Period", "T = 1/f"},
    {"Waves, Sound, and Optics", "SHM in Time", "x(t) = A*cos(omega*t) = A*cos(2*pi*f*t)"},
    {"Waves, Sound, and Optics", "SHM in Space", "y(x) = A*cos(2*pi*x/lambda)"},
    {"Waves, Sound, and Optics", "Beat Frequency", "|f_beat| = |f1 - f2|"},

    {"Modern Physics", "Photon Energy", "E = h*f"},
    {"Modern Physics", "de Broglie Wavelength", "lambda = h/p"},
    {"Modern Physics", "Photon Wavelength", "lambda = c/f"},
    {"Modern Physics", "Wien's Law", "lambda_max = b/T"},
    {"Modern Physics", "Stefan-Boltzmann", "P = A*sigma*T^4"},
    {"Modern Physics", "Photoelectric Effect", "K_max = h*f - phi"},
    {"Modern Physics", "Compton Shift", "Delta lambda = (h/(m_e*c))*(1-cos(theta))"},
    {"Modern Physics", "Mass-Energy", "E = m*c^2"},
    {"Modern Physics", "Exponential Decay", "N = N0*e^(-lambda*t)"},
    {"Modern Physics", "Half-Life Relation", "lambda = ln(2)/t_1/2"}
};

static const char *const constant_categories[] = {
    "Fundamental Constants",
    "Gravity and Atmosphere",
    "Conversion Factors"
};

static const ConstantInfo constant_table[] = {
    {"Fundamental Constants", "Avogadro Number (N0)", "6.02e23 1/mol"},
    {"Fundamental Constants", "Gas Constant (R)", "8.31 J/(mol*K)"},
    {"Fundamental Constants", "Boltzmann Constant (k_B)", "1.38e-23 J/K"},
    {"Fundamental Constants", "Coulomb Constant (k)", "9.0e9 N*m^2/C^2"},
    {"Fundamental Constants", "Proton Mass (m_p)", "1.67e-27 kg"},
    {"Fundamental Constants", "Neutron Mass (m_n)", "1.67e-27 kg"},
    {"Fundamental Constants", "Electron Mass (m_e)", "9.11e-31 kg"},
    {"Fundamental Constants", "Elementary Charge (e)", "1.60e-19 C"},
    {"Fundamental Constants", "Vacuum Permittivity (eps0)", "8.85e-12 C^2/(N*m^2)"},
    {"Fundamental Constants", "Vacuum Permeability (mu0)", "4*pi*1e-7 (T*m)/A"},
    {"Fundamental Constants", "Planck Constant (h)", "6.63e-34 J*s"},
    {"Fundamental Constants", "hc", "1.99e-25 J*m = 1240 eV*nm"},
    {"Fundamental Constants", "Speed of Light (c)", "3.00e8 m/s"},
    {"Fundamental Constants", "Wien Constant (b)", "2.90e-3 m*K"},
    {"Fundamental Constants", "Stefan-Boltzmann (sigma)", "5.67e-8 W/(m^2*K^4)"},
    {"Fundamental Constants", "Atomic Mass Unit (1u)", "1.66e-27 kg = 931 MeV/c^2"},
    {"Gravity and Atmosphere", "Gravitational Constant (G)", "6.67e-11 N*m^2/kg^2"},
    {"Gravity and Atmosphere", "Earth gravity (g)", "9.8 m/s^2"},
    {"Gravity and Atmosphere", "Earth field strength", "9.8 N/kg"},
    {"Gravity and Atmosphere", "Standard atmosphere", "1 atm = 1.0e5 Pa"},
    {"Conversion Factors", "Energy", "1 eV = 1.60e-19 J"},
    {"Conversion Factors", "Length", "1 nm = 1e-9 m"},
    {"Conversion Factors", "Pressure", "1 atm = 101325 Pa (exact)"},
    {"Conversion Factors", "Angle", "pi rad = 180 deg"},
    {"Conversion Factors", "Speed", "1 m/s = 3.6 km/h"}
};

static void show_equation(const EquationInfo *equation) {
    ui_clear();
    ui_println("Equation Viewer");
    ui_println("--------------");
    ui_println(equation->category);
    ui_println(equation->name);
    ui_println(equation->formula);
    ui_wait_for_key();
}

static void show_constant(const ConstantInfo *constant) {
    ui_clear();
    ui_println("Constant Viewer");
    ui_println("---------------");
    ui_println(constant->category);
    ui_println(constant->name);
    ui_println(constant->value);
    ui_wait_for_key();
}

void catalog_view_equations(void) {
    const size_t category_count = sizeof(equation_categories) / sizeof(equation_categories[0]);
    const size_t equation_count = sizeof(equation_table) / sizeof(equation_table[0]);
    size_t equation_indices[MAX_ITEMS];
    const char *names[MAX_ITEMS];
    int category_choice;

    while (true) {
        size_t matched_count = 0;
        size_t i;
        int equation_choice;

        category_choice = ui_select_from_items("Equation Categories", equation_categories, category_count);
        if (category_choice < 0) {
            return;
        }

        for (i = 0; i < equation_count; i++) {
            if (strcmp(equation_table[i].category, equation_categories[category_choice]) == 0) {
                if (matched_count < MAX_ITEMS) {
                    equation_indices[matched_count] = i;
                    names[matched_count] = equation_table[i].name;
                    matched_count++;
                }
            }
        }

        if (matched_count == 0U) {
            ui_clear();
            ui_println("No equations found.");
            ui_wait_for_key();
            continue;
        }

        while (true) {
            equation_choice = ui_select_from_items(equation_categories[category_choice], names, matched_count);
            if (equation_choice < 0) {
                break;
            }

            show_equation(&equation_table[equation_indices[equation_choice]]);
        }
    }
}

void catalog_view_constants(void) {
    const size_t category_count = sizeof(constant_categories) / sizeof(constant_categories[0]);
    const size_t constant_count = sizeof(constant_table) / sizeof(constant_table[0]);
    size_t constant_indices[MAX_ITEMS];
    const char *names[MAX_ITEMS];
    int category_choice;

    while (true) {
        size_t matched_count = 0;
        size_t i;
        int constant_choice;

        category_choice = ui_select_from_items("Constant Categories", constant_categories, category_count);
        if (category_choice < 0) {
            return;
        }

        for (i = 0; i < constant_count; i++) {
            if (strcmp(constant_table[i].category, constant_categories[category_choice]) == 0) {
                if (matched_count < MAX_ITEMS) {
                    constant_indices[matched_count] = i;
                    names[matched_count] = constant_table[i].name;
                    matched_count++;
                }
            }
        }

        if (matched_count == 0U) {
            ui_clear();
            ui_println("No constants found.");
            ui_wait_for_key();
            continue;
        }

        while (true) {
            constant_choice = ui_select_from_items(constant_categories[category_choice], names, matched_count);
            if (constant_choice < 0) {
                break;
            }

            show_constant(&constant_table[constant_indices[constant_choice]]);
        }
    }
}
