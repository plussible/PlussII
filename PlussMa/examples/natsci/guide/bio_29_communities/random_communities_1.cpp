#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a random community of 4 species: -1 on the diagonal (each species regulates itself) and random interactions of standard deviation 0.5
  const auto m = community::random_community(4, 1, 0.5, 1.0, 0.0, 1.0, 5);
  out.writeln("shape of the batch  ", std::vector<double>{static_cast<double>(m.size(0)), static_cast<double>(m.size(1)), static_cast<double>(m.size(2))});
  const auto a = m.select(0, 0);
  for (std::int64_t i = 0; i < 4; ++i) out.writeln("row ", std::vector<double>{static_cast<double>(i)}, " ", flat(a.select(0, i)));
  out.writeln("diagonal            ", flat(a.diagonal()));
  // a different seed gives a different community, the same seed the same one
  const auto same = community::random_community(4, 1, 0.5, 1.0, 0.0, 1.0, 5), other = community::random_community(4, 1, 0.5, 1.0, 0.0, 1.0, 6);
  out.writeln("same seed, largest difference       ", std::vector<double>{same.sub(m).abs().max().item<double>()});
  out.writeln("other seed, largest difference      ", std::vector<double>{other.sub(m).abs().max().item<double>()});
}
