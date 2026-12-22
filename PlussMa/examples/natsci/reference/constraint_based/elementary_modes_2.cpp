#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A, R2: A <-> B, R3: B ->, R4: A ->, R5: -> B
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0, -1.0, 0.0,   0.0, 1.0, -1.0, 0.0, 1.0}).reshape({2, 5});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, -10.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 10.0, 10.0, 10.0, 10.0})};
  const auto m = met::elementary_modes(net);
  out.writeln("number of modes =", m.size(0));
  for (std::int64_t i = 0; i < m.size(0); ++i)
    out.writeln(m.select(0, i).items<double>());
}
