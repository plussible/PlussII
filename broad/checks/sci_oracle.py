import os
import numpy as np
from scipy import integrate, optimize, special
sol = integrate.solve_ivp(lambda t, y: [y[1], -y[0]], [0, 10], [1, 0], rtol=1e-13, atol=1e-13)
print("y(10), y'(10)", sol.y[0, -1], sol.y[1, -1], "(cos 10, -sin 10)", np.cos(10), -np.sin(10))
print("normal mass", special.erf(1.96 / np.sqrt(2)))
n = 200; i = np.arange(1, n + 1); print("poisson x[100]", 0.5 * i[99] * (n + 1 - i[99]))
r = optimize.minimize(lambda p: 100 * (p[1] - p[0] ** 2) ** 2 + (1 - p[0]) ** 2, [-1.2, 1.0], method="BFGS", tol=1e-12)
print("rosenbrock", r.x)
print("pendulum period L=2", 2 * np.pi * np.sqrt(2 / 9.81), "L=0.5", 2 * np.pi * np.sqrt(0.5 / 9.81))
