// Prints the project's numbers for comparison with checks/sci_oracle.py.   pluss run src/apps/checks.cpp
#include <iomanip>
#include <iostream>

#include "02_scientific_computing/physics.h"

int main() {
  const auto y = sci::oscillator(10.0, 2000).host<double>();
  std::int64_t iterations = 0;
  const auto x = sci::poisson_solution(200, &iterations).host<double>();
  const auto r = sci::rosenbrock_minimum().host<double>();
  std::cout << std::setprecision(12) << "y(10) " << y[0] << " y'(10) " << y[1] << "\n"
            << "normal mass " << sci::normal_mass(-1.96, 1.96) << "\n"
            << "poisson x[100] " << x[99] << " in " << iterations << " iterations\n"
            << "rosenbrock " << r[0] << " " << r[1] << "\n";
}
