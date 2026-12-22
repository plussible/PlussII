#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ion = pluss::subsp::natsci::biology::biophysics::ionization;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  for (const std::string &s : {std::string(""), std::string("GGBG")}) {
    try {
      ion::protein_groups({s});
    } catch (const pluss::Error &e) {
      out.writeln(e.message());
    }
  }
}
