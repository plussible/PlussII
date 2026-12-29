// Evaluates the density, log density, distribution function, log distribution function and quantile of distribution
// families on the points of a case file written by stats_distr_parity.R, so the R run and this run use the same points.
//
//   stats_distr_parity <cases file> <output file>
//
// Case line:   <kind name> <parameters...> | <x points...> | <probabilities...>
// Output line: <case number> <function> <values...>   (a function that raises pluss::Error prints ERR and the message)
#include <pluss/ma.h>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace distr = pluss::subsp::stats::distr;
namespace dst = distr::dst;

namespace {

const std::map<std::string, dst::Kind>& kinds() {
  static const std::map<std::string, dst::Kind> k = {
      {"Normal", dst::Normal}, {"Lognormal", dst::Lognormal}, {"Uniform", dst::Uniform},
      {"Exponential", dst::Exponential}, {"Gamma", dst::Gamma}, {"ChiSquare", dst::ChiSquare},
      {"ChiSquareNoncentral", dst::ChiSquareNoncentral}, {"Beta", dst::Beta}, {"StudentT", dst::StudentT},
      {"F", dst::F}, {"FNoncentral", dst::FNoncentral}, {"Cauchy", dst::Cauchy}, {"Logistic", dst::Logistic},
      {"Weibull", dst::Weibull}, {"Binomial", dst::Binomial}, {"Poisson", dst::Poisson},
      {"Geometric", dst::Geometric}, {"NegativeBinomial", dst::NegativeBinomial},
      {"Hypergeometric", dst::Hypergeometric}, {"Laplace", dst::Laplace}, {"ExtremeValue", dst::ExtremeValue},
      {"Pareto", dst::Pareto}, {"Lomax", dst::Lomax}, {"Rayleigh", dst::Rayleigh},
      {"InverseGaussian", dst::InverseGaussian}, {"Bernoulli", dst::Bernoulli}, {"Gompertz", dst::Gompertz}};
  return k;
}

std::vector<double> numbers(const std::string& s) {
  std::istringstream in(s);
  std::vector<double> v;
  std::string t;
  while (in >> t) v.push_back(std::stod(t));
  return v;
}

void put(std::ofstream& out, int id, const char* fn, const pluss::Series& s) {
  out << id << ' ' << fn;
  char buf[64];
  for (double v : s.to(pluss::pCPU, pluss::ScalarType::Float64).reshape({-1}).items<double>()) {
    std::snprintf(buf, sizeof buf, " %.17g", v);
    out << buf;
  }
  out << '\n';
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) {
    std::cerr << "usage: stats_distr_parity <cases> <output>\n";
    return 2;
  }
  std::ifstream in(argv[1]);
  std::ofstream out(argv[2]);
  const auto f64 = pluss::Config{}.with_dtype(pluss::ScalarType::Float64);
  std::string line;
  int id = 0;
  while (std::getline(in, line)) {
    ++id;
    if (line.empty()) continue;
    const auto a = line.find('|'), b = line.find('|', a + 1);
    std::istringstream head(line.substr(0, a));
    std::string name;
    head >> name;
    std::string rest;
    std::getline(head, rest);
    const auto params = numbers(rest);
    const auto xs = numbers(line.substr(a + 1, b - a - 1));
    const auto ps = numbers(line.substr(b + 1));
    const auto it = kinds().find(name);
    if (it == kinds().end()) {
      out << id << " ERR unknown kind " << name << '\n';
      continue;
    }
    const distr::Distribution d(it->second, params);
    const auto x = pluss::make_series(xs, f64);
    const auto p = pluss::make_series(ps, f64);
    auto run = [&](const char* fn, auto&& f) {
      try {
        put(out, id, fn, f());
      } catch (const pluss::Error& e) {
        out << id << ' ' << fn << " ERR " << e.message() << '\n';
      }
    };
    if (!xs.empty()) {
      run("pdf", [&] { return d.pdf(x); });
      run("logpdf", [&] { return d.logpdf(x); });
      run("cdf", [&] { return d.cdf(x); });
      run("logcdf", [&] { return d.logcdf(x); });
    }
    if (!ps.empty()) run("icdf", [&] { return d.icdf(p); });
  }
  return 0;
}
