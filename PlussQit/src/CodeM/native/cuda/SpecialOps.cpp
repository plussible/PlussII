#include "CodeM/native/cuda/SpecialOps.h"

// Without a CUDA compiler there are no kernels; SpecialKernels.cu has them otherwise.
#if !(defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA)
namespace pluss::codem::native::cuda {

bool run_special(Special, const Series&, const Series&, double, Series&) { return false; }
bool run_integer(Integer, const Series&, const Series&, Series&) { return false; }

}  // namespace pluss::codem::native::cuda
#endif
