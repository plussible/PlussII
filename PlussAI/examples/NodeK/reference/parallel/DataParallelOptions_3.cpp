#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // The policies are values of two enumerations: BufferPolicy::Refuse, Primary, Average; LossReduction::Mean, Sum.
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Average;
  options.reduction = pluss::nn::LossReduction::Sum;
  out.writeln("averaged buffers", options.buffers == par::BufferPolicy::Average, "summed loss", options.reduction == pluss::nn::LossReduction::Sum);
}
