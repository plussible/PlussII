#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // The defaults: a model with buffers is refused, the loss is a mean, every thread may run a replica.
  const par::DataParallelOptions defaults;
  out.writeln("buffers refused", defaults.buffers == par::BufferPolicy::Refuse, "mean", defaults.reduction == pluss::nn::LossReduction::Mean,
              "workers", defaults.workers);
}
