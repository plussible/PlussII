#include <mix/stats.h>

namespace mix {

double mean_reading() { return pluss::make_series({2.0, 4.0, 9.0}).mean().item<double>(); }

}  // namespace mix
