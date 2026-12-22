#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const std::int64_t s = 200;
  const double sigma = 0.3, connectance = 0.4, tau = -0.6, d = 1.0;
  const auto m = com::random_community(s, 4, sigma, connectance, tau, d, 3);
  const auto eye = pluss::series::eye(s, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  const auto off = m.add(eye.mul(d));
  const auto linked = off.ne(0.0).to(pluss::ScalarType::Float64);
  const double pairs = static_cast<double>(s * (s - 1));
  out.writeln("diagonal          =", m.select(0, 0).select(0, 0).select(0, 0).item<double>());
  out.writeln("connectance       =", linked.sum().item<double>() / (4.0 * pairs), " set", connectance);
  out.writeln("variance of links =", off.square().sum().item<double>() / linked.sum().item<double>(), " set", sigma * sigma);
  out.writeln("correlation       =", off.mul(off.transpose(-1, -2)).sum().item<double>() / (linked.sum().item<double>() * sigma * sigma), " set", tau);
}
