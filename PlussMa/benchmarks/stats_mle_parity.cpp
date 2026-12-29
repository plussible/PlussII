// Fits distributions by maximum likelihood on the cases of a file written by stats_mle_parity.R, so the R run and this run
// use the same data.
//
//   stats_mle_parity <cases file> <output file>
//
// Case line:   <id> <kind name> <starting parameters...> | <data>
// Output line: <id> <name> <values...>   (a fit that raises pluss::Error prints <id> ERR and the message)
#include <pluss/ma.h>

#include <fstream>
#include <iomanip>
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
      {"Normal", dst::Normal}, {"Lognormal", dst::Lognormal}, {"Exponential", dst::Exponential}, {"Beta", dst::Beta},
      {"Cauchy", dst::Cauchy}, {"Logistic", dst::Logistic}, {"Weibull", dst::Weibull}, {"Poisson", dst::Poisson},
      {"Laplace", dst::Laplace}, {"Rayleigh", dst::Rayleigh}, {"Geometric", dst::Geometric}};
  return k;
}

std::vector<double> numbers(const std::string& s) {
  std::istringstream in(s);
  std::vector<double> v;
  std::string t;
  while (in >> t) v.push_back(std::stod(t));
  return v;
}

struct Out {
  std::ofstream f;
  std::string id;
  void put(const char* name, const std::vector<double>& v) {
    f << id << ' ' << name << std::setprecision(17);
    for (double x : v) f << ' ' << x;
    f << '\n';
  }
};

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::cerr << "usage: stats_mle_parity <cases> <output>\n"; return 2; }
  std::ifstream in(argv[1]);
  Out out{std::ofstream(argv[2]), ""};
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    const auto bar = line.find('|');
    std::istringstream head(line.substr(0, bar));
    std::string name, t, rest;
    head >> out.id >> name;
    while (head >> t) rest += t + " ";
    try {
      const auto start = numbers(rest);
      const auto data = numbers(line.substr(bar + 1));
      const distr::Distribution d(kinds().at(name), start);
      const auto x = pluss::make_series(data, {static_cast<std::int64_t>(data.size())}).to(pluss::ScalarType::Float64);
      const auto fit = d.MLE(x, start);
      out.put("params", fit.params);
      out.put("loglik", {fit.loglik});
      out.put("se", fit.std_err());
      out.put("converged", {fit.converged ? 1.0 : 0.0});
    } catch (const pluss::Error& e) {
      out.f << out.id << " ERR " << e.message() << '\n';
    }
  }
  return 0;
}
