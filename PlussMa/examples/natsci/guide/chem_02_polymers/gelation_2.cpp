#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace step_growth = chemistry::step_growth;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // second-order step growth with rate constant k and initial concentration c0: conversion against time, and the degree of polymerization 1/(1-p)
  const auto t = vec({1.0, 10.0, 100.0, 1000.0});
  const auto p = step_growth::conversion_second_order(t, 0.01, 1.0);
  out.writeln("time                          ", flat(t));
  out.writeln("conversion p = k c0 t/(1+k c0 t) ", flat(p));
  out.writeln("degree of polymerization 1/(1-p) ", flat(p.neg().add(1.0).reciprocal()));
  // an imbalance of the two groups limits the conversion: r = 0.9, i.e. 10 percent too few A groups
  out.writeln("conversion with imbalance r = 0.9 ", flat(step_growth::conversion_imbalanced(t, 0.01, 1.0, 0.9)));
}
