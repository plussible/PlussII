#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace ionization = biology::biophysics::ionization;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // three short peptides: one rich in lysine and arginine, one rich in aspartate and glutamate, one balanced
  const std::vector<std::string> sequences = {"KKRKRHK", "DDEEDEY", "AGKDEGA"};
  const auto groups = ionization::protein_groups(sequences);
  out.writeln("isoelectric point  ", flat(ionization::isoelectric_point(groups.counts, groups.pka, groups.sign)));
  for (double ph : {2.0, 7.0, 12.0})
    out.writeln("net charge at pH ", ph, "  ", flat(ionization::charge(groups.counts, groups.pka, groups.sign, vec({ph, ph, ph}))));
  out.writeln("buffer capacity at pH 7  ", flat(ionization::buffer_capacity(groups.counts, groups.pka, groups.sign, vec({7.0, 7.0, 7.0}))));
}
