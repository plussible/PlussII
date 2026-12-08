#include "CodeM/native/cuda/TensorOps.h"

// Without a CUDA compiler there are no kernels; TensorKernels.cu has them otherwise.
#if !(defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA)
namespace pluss::codem::native::cuda {

bool run_gather(const Series&, std::int64_t, const Series&, Series&) { return false; }
bool run_scatter(Series&, std::int64_t, const Series&, const Series&, bool) { return false; }
bool run_scatter_reduce(Series&, std::int64_t, const Series&, const Series&, Reduce, bool, bool, double) { return false; }
bool run_draw(const Series&, const Series&, Series&) { return false; }
bool run_batched_matmul(const Series&, const Series&, Series&) { return false; }
bool run_cat(std::span<const Series>, std::int64_t, Series&) { return false; }
bool run_stack(std::span<const Series>, std::int64_t, Series&) { return false; }

bool run_scan(const Series&, std::int64_t, bool, Series&) { return false; }
bool run_flip(const Series&, std::int64_t, Series&) { return false; }
bool run_classify(Classify, const Series&, Series&) { return false; }
Series run_masked_select(const Series&, const Series&) { return pluss::series::undefined(); }
Series run_nonzero(const Series&) { return pluss::series::undefined(); }
std::pair<Series, Series> run_sort(const Series&, std::int64_t, bool) {
  return {pluss::series::undefined(), pluss::series::undefined()};
}
Series run_unique(const Series&) { return pluss::series::undefined(); }

} // namespace pluss::codem::native::cuda
#endif
