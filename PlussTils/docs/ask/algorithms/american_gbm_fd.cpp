#include <pluss/error.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Inputs {
  bool call;
  double spot, strike, rate, dividend_yield, volatility, maturity, stock_max;
  int stock_nodes, time_steps;
};

double price_fd(const Inputs& in, bool american) {
  const int m = in.stock_nodes;
  const double ds = in.stock_max / m;
  const double dt = in.maturity / in.time_steps;
  const auto payoff = [&](double stock) {
    return std::max(in.call ? stock - in.strike : in.strike - stock, 0.0);
  };
  std::vector<double> old(m + 1), next(m + 1);
  for (int i = 0; i <= m; ++i) old[i] = payoff(i * ds);

  for (int time = 1; time <= in.time_steps; ++time) {
    const double tau = time * dt;
    if (in.call) {
      old[0] = 0.0;
      next[0] = 0.0;
      const double european_edge = std::max(in.stock_max * std::exp(-in.dividend_yield * tau)
                                            - in.strike * std::exp(-in.rate * tau), 0.0);
      next[m] = american ? std::max(payoff(in.stock_max), european_edge) : european_edge;
    } else {
      next[0] = american ? in.strike : in.strike * std::exp(-in.rate * tau);
      next[m] = 0.0;
    }
    for (int i = 1; i < m; ++i) next[i] = old[i];

    bool converged = false;
    for (int iteration = 0; iteration < 10000; ++iteration) {
      double largest_change = 0.0;
      for (int i = 1; i < m; ++i) {
        const double diffusion = 0.5 * in.volatility * in.volatility * i * i;
        const double drift = (in.rate - in.dividend_yield) * i;
        const double lower = dt * (diffusion + std::max(-drift, 0.0));
        const double upper = dt * (diffusion + std::max(drift, 0.0));
        const double diagonal = 1.0 + lower + upper + in.rate * dt;
        const double continuation = (old[i] + lower * next[i - 1] + upper * next[i + 1]) / diagonal;
        double updated = next[i] + 1.2 * (continuation - next[i]);
        if (american) updated = std::max(updated, payoff(i * ds));
        largest_change = std::max(largest_change, std::abs(updated - next[i]));
        next[i] = updated;
      }
      if (largest_change < 1e-10) { converged = true; break; }
    }
    if (!converged) throw pluss::Error("finite-difference solve did not converge; change the grid or solver settings");
    old.swap(next);
  }

  int left = static_cast<int>(in.spot / ds);
  if (left >= m) left = m - 1;
  const double weight = (in.spot - left * ds) / ds;
  return old[left] * (1.0 - weight) + old[left + 1] * weight;
}

double read_double(const char* text) {
  std::size_t used = 0;
  double value = 0.0;
  try { value = std::stod(text, &used); }
  catch (const std::exception&) { throw pluss::Error("invalid numeric argument"); }
  if (used != std::strlen(text)) throw pluss::Error("invalid numeric argument");
  return value;
}

int read_int(const char* text) {
  std::size_t used = 0;
  int value = 0;
  try { value = std::stoi(text, &used); }
  catch (const std::exception&) { throw pluss::Error("invalid integer argument"); }
  if (used != std::strlen(text)) throw pluss::Error("invalid integer argument");
  return value;
}

int main(int argc, char** argv) {
  if (argc != 11) {
    std::cerr << "usage: option put|call spot strike rate dividend_yield volatility maturity stock_nodes time_steps stock_max\n";
    return 2;
  }
  try {
    const std::string kind = argv[1];
    if (kind != "put" && kind != "call") throw pluss::Error("option type must be put or call");
    Inputs in{kind == "call", read_double(argv[2]), read_double(argv[3]), read_double(argv[4]),
              read_double(argv[5]), read_double(argv[6]), read_double(argv[7]), read_double(argv[10]),
              read_int(argv[8]), read_int(argv[9])};
    if (!std::isfinite(in.spot) || !std::isfinite(in.strike) || !std::isfinite(in.rate) ||
        !std::isfinite(in.dividend_yield) || !std::isfinite(in.volatility) ||
        !std::isfinite(in.maturity) || !std::isfinite(in.stock_max) ||
        in.spot <= 0.0 || in.strike <= 0.0 || in.rate < 0.0 || in.dividend_yield < 0.0 ||
        in.volatility <= 0.0 || in.maturity <= 0.0 ||
        in.stock_max <= std::max(in.spot, in.strike) ||
        in.stock_nodes < 16 || in.time_steps < 1 ||
        static_cast<long long>(in.stock_nodes) * in.time_steps > 4000000LL) {
      throw pluss::Error("invalid inputs: use positive spot/strike/volatility/maturity, nonnegative rates, "
                         "stock_max above spot and strike, at least 16 stock nodes, and a grid of at most 4,000,000 cells");
    }
    const double american = price_fd(in, true);
    const double european = price_fd(in, false);
    const double intrinsic = std::max(in.call ? in.spot - in.strike : in.strike - in.spot, 0.0);
    if (!std::isfinite(american) || american + 1e-7 < intrinsic || american + 1e-7 < european)
      throw pluss::Error("numerical check failed; refine the grid or widen stock_max");
    std::cout << std::setprecision(10) << "American = " << american << "\nEuropean grid check = " << european << '\n';
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
