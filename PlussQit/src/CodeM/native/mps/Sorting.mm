#include "CodeM/native/mps/Sorting.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/OpsInternal.h"
#include "CodeM/core/Series.h"
#include "CodeM/core/SeriesTape.h"
#include "CodeM/native/cpu/SortingKernels.h"
#include "CodeM/native/mps/BufferCache.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalPerformanceShadersGraph/MetalPerformanceShadersGraph.h>
#import <MetalPerformanceShadersGraph/MPSGraphSortOps.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace pluss::codem::native::mps {
namespace {

[[noreturn]] void fail_(const std::string& msg) {
  throw_error(msg);
}

bool sort_runtime_available_() noexcept {
  if (!runtime_available()) {
    return false;
  }
  if (@available(macOS 13.0, *)) {
    return [MPSGraph instancesRespondToSelector:@selector(sortWithTensor:axis:descending:name:)] &&
        [MPSGraph instancesRespondToSelector:@selector(argSortWithTensor:axis:descending:name:)];
  }
  return false;
}

bool mps_dtype_for_(ScalarType st, MPSDataType& out) noexcept {
  switch (st) {
    case ScalarType::Float16:
      out = MPSDataTypeFloat16;
      return true;
    case ScalarType::Float32:
      out = MPSDataTypeFloat32;
      return true;
    case ScalarType::Int32:
      out = MPSDataTypeInt32;
      return true;
    case ScalarType::Int64:
      out = MPSDataTypeInt64;
      return true;
    default:
      return false;
  }
}

bool is_float_dtype_(ScalarType st) noexcept {
  switch (st) {
    case ScalarType::Float16:
    case ScalarType::BFloat16:
    case ScalarType::Float32:
    case ScalarType::Float64:
    case ScalarType::Float8E4M3FN:
    case ScalarType::Float8E5M2:
      return true;
    default:
      return false;
  }
}

ScalarType selection_compute_dtype_(ScalarType st) noexcept {
  switch (st) {
    case ScalarType::Float16:
    case ScalarType::Float32:
    case ScalarType::Int32:
    case ScalarType::Int64: // sorted as int64: a 32-bit lane would corrupt values outside the int32 range
      return st;
    case ScalarType::Complex64:
    case ScalarType::Complex128:
      return ScalarType::Complex64;
    default:
      return is_float_dtype_(st) ? ScalarType::Float32 : ScalarType::Int32;
  }
}

MPSShape* mps_shape_for_(std::span<const std::int64_t> shape) {
  if (shape.empty()) {
    return @[ @1 ];
  }
  NSMutableArray<NSNumber*>* arr = [NSMutableArray arrayWithCapacity:shape.size()];
  for (const auto v : shape) {
    [arr addObject:@(static_cast<NSInteger>(v))];
  }
  return arr;
}

std::size_t nbytes_(const Series& x) {
  return static_cast<std::size_t>(std::max<std::int64_t>(x.numel(), 0)) * static_cast<std::size_t>(x.itemsize());
}

bool device_orders_integers_(ScalarType dtype);

std::pair<Series, Series> sort_or_topk_impl_(
    const Series& a,
    std::int64_t dim,
    bool descending,
    std::int64_t k_or_neg1,
    bool probing = false) {
  if (!sort_runtime_available_()) {
    fail_(std::string("mps::sorting: MPSGraph sort/argsort is unavailable (") + runtime_error_cstr() + ")");
  }
  if (a.platform() != Platform::MPS) {
    fail_("mps::sorting: expected MPS input");
  }
  if (a.dim() <= 0) {
    fail_("mps::sorting: expected rank >= 1 input");
  }
  if (dtype_of(a.scalar_type()).is_complex()) {
    fail_("mps::sorting: complex dtype is unsupported");
  }

  const ScalarType compute_dtype = selection_compute_dtype_(a.scalar_type());
  if (compute_dtype == ScalarType::Complex64) {
    fail_("mps::sorting: unsupported compute dtype");
  }
  if (!probing && (compute_dtype == ScalarType::Int64 || compute_dtype == ScalarType::Int32) &&
      !device_orders_integers_(compute_dtype)) {
    fail_("mps::sorting: this GPU does not order these integers exactly");
  }

  Series input = a.is_contiguous() ? a : a.contiguous();
  if (input.scalar_type() != compute_dtype) {
    input = input.to(compute_dtype).contiguous();
  }

  const auto nd = input.dim();
  if (dim < 0) {
    dim += nd;
  }
  if (dim < 0 || dim >= nd) {
    fail_("mps::sorting: dim out of range");
  }

  std::vector<std::int64_t> out_shape(input.sizes().begin(), input.sizes().end());
  if (k_or_neg1 >= 0) {
    const auto dsz = out_shape[static_cast<std::size_t>(dim)];
    if (k_or_neg1 < 0 || k_or_neg1 > dsz) {
      fail_("mps::sorting: k out of range");
    }
    out_shape[static_cast<std::size_t>(dim)] = k_or_neg1;
  }

  Series values = pluss::codem::factory::zeros(out_shape, compute_dtype).to(Platform::MPS).contiguous();
  Series indices = pluss::codem::factory::zeros(out_shape, ScalarType::Int64).to(Platform::MPS).contiguous();

  @autoreleasepool {
    id<MTLDevice> device = shared_device_mm();
    id<MTLCommandQueue> queue = shared_queue_mm();
    if (device == nil || queue == nil) {
      fail_("mps::sorting: missing shared Metal runtime");
    }

    MPSDataType compute_mps_dtype = MPSDataTypeInvalid;
    if (!mps_dtype_for_(compute_dtype, compute_mps_dtype)) {
      fail_("mps::sorting: unsupported compute dtype for graph feed");
    }

    MPSShape* input_shape = mps_shape_for_(input.sizes());
    MPSShape* output_shape = mps_shape_for_(out_shape);

    MPSGraph* graph = [[MPSGraph alloc] init];
    MPSGraphTensor* input_tensor = [graph placeholderWithShape:input_shape dataType:compute_mps_dtype name:nil];
    MPSGraphTensor* sorted_tensor =
        [graph sortWithTensor:input_tensor axis:static_cast<NSInteger>(dim) descending:descending name:@"sort_out"];
    MPSGraphTensor* argsort_tensor =
        [graph argSortWithTensor:input_tensor axis:static_cast<NSInteger>(dim) descending:descending name:@"argsort_out"];

    if (k_or_neg1 >= 0) {
      sorted_tensor = [graph sliceTensor:sorted_tensor
                               dimension:static_cast<NSUInteger>(dim)
                                   start:0
                                  length:static_cast<NSUInteger>(k_or_neg1)
                                    name:@"topk_values"];
      argsort_tensor = [graph sliceTensor:argsort_tensor
                                dimension:static_cast<NSUInteger>(dim)
                                    start:0
                                   length:static_cast<NSUInteger>(k_or_neg1)
                                     name:@"topk_indices"];
    }

    MPSGraphTensor* argsort_i64 = [graph castTensor:argsort_tensor toType:MPSDataTypeInt64 name:@"argsort_i64"];

    const Bound in_buf = bind_read_mm(input, nbytes_(input));
    const Bound values_buf = bind_write_mm(values, nbytes_(values));
    const Bound indices_buf = bind_write_mm(indices, nbytes_(indices));
    if (in_buf.buffer == nil || values_buf.buffer == nil || indices_buf.buffer == nil) {
      fail_("mps::sorting: failed to acquire device buffers");
    }

    MPSGraphTensorData* in_data =
        [[MPSGraphTensorData alloc] initWithMTLBuffer:from_start(in_buf, nbytes_(input)) shape:input_shape dataType:compute_mps_dtype];
    MPSGraphTensorData* values_data =
        [[MPSGraphTensorData alloc] initWithMTLBuffer:at_start(values_buf) shape:output_shape dataType:compute_mps_dtype];
    MPSGraphTensorData* indices_data =
        [[MPSGraphTensorData alloc] initWithMTLBuffer:at_start(indices_buf) shape:output_shape dataType:MPSDataTypeInt64];
    if (in_data == nil || values_data == nil || indices_data == nil) {
      fail_("mps::sorting: failed to create graph tensor data bindings");
    }

    NSDictionary* feeds = @{input_tensor : in_data};
    NSDictionary* results = @{sorted_tensor : values_data, argsort_i64 : indices_data};
    [graph runWithMTLCommandQueue:queue feeds:feeds targetOperations:nil resultsDictionary:results];
  }

  device_wrote(values, nullptr);
  device_wrote(indices, nullptr);

  // The graph sort leaves equal values in any order. A full sort puts them back in their original order: number the runs
  // of equal values, then sort by (run, position), which has no ties. All of it stays on the device.
  const std::int64_t length = out_shape[static_cast<std::size_t>(dim)];
  if (k_or_neg1 < 0 && length > 1 && values.numel() > 0) {
    series_tape::DisableGrad no_grad;
    const Series head = values.slice(dim, 1, length).contiguous();
    const Series behind = values.slice(dim, 0, length - 1).contiguous();
    Series changed = ops_internal::ne(head, behind);
    if (dtype_of(values.scalar_type()).is_floating()) {
      changed = ops_internal::logical_and(
          changed, ops_internal::logical_not(ops_internal::logical_and(ops_internal::isnan(head), ops_internal::isnan(behind))));
    }
    const Series first = pluss::codem::factory::zeros(values.slice(dim, 0, 1).contiguous().sizes(), ScalarType::Int32)
                             .to(Platform::MPS);
    // Every GPU orders Float32 keys exactly up to 2^24; longer sorts need the int64 lane.
    const ScalarType key_dtype = length <= 4096 ? ScalarType::Float32 : ScalarType::Int64;
    const Series run = first.unite({changed.to(ScalarType::Int32)}, dim).cumsum(dim, false).to(key_dtype);
    const Series width = pluss::codem::factory::full({}, static_cast<double>(length), key_dtype).to(Platform::MPS);
    const Series key = ops_internal::add(ops_internal::mul(run, width), indices.to(key_dtype));
    const Series order = sort_or_topk_impl_(key, dim, /*descending=*/false, /*k_or_neg1=*/length).second;
    indices = indices.gather(dim, order).contiguous();
    values = input.gather(dim, indices).contiguous();
  }

  if (values.scalar_type() != a.scalar_type()) {
    values = values.to(a.scalar_type()).contiguous();
  }
  return {values, indices};
}

// Some GPUs, virtual ones among them, compare integers as floating point and so tie or misorder large values. Each
// integer lane is asked once to order three values that only an exact comparison can tell apart.
bool device_orders_integers_(ScalarType dtype) {
  const auto probe = [](auto big, ScalarType st) {
    using T = decltype(big);
    Series values = pluss::codem::factory::empty({3}, st, Platform::CPU);
    T* v = reinterpret_cast<T*>(values.raw_data());
    v[0] = static_cast<T>(big + 3);
    v[1] = static_cast<T>(big + 1);
    v[2] = static_cast<T>(big + 2);
    const Series x = values.to(Platform::MPS);
    const Series order = sort_or_topk_impl_(x, 0, /*descending=*/false, /*k_or_neg1=*/3, /*probing=*/true).second;
    return order.to(Platform::CPU).host<std::int64_t>() == std::vector<std::int64_t>{1, 2, 0};
  };
  if (dtype == ScalarType::Int64) {
    static const bool exact = probe(std::int64_t{1} << 40, ScalarType::Int64);
    return exact;
  }
  static const bool exact = probe(std::int32_t{1} << 30, ScalarType::Int32);
  return exact;
}

} // namespace

bool supports_sort_selection(const Series& a, std::int64_t dim, bool stable) noexcept {
  (void)stable;  // every full sort keeps equal values in their original order
  if (!sort_runtime_available_()) {
    return false;
  }
  if (!a.defined() || a.platform() != Platform::MPS || a.dim() <= 0 || a.numel() == 0) {
    return false;
  }
  if (dtype_of(a.scalar_type()).is_complex()) {
    return false;
  }
  const auto nd = a.dim();
  if (dim < -nd || dim >= nd) {
    return false;
  }
  return true;
}

std::pair<Series, Series> sort_with_indices(const Series& a, std::int64_t dim, bool descending) {
  return sort_or_topk_impl_(a, dim, descending, /*k_or_neg1=*/-1);
}

std::pair<Series, Series> topk_with_indices(const Series& a, std::int64_t k, std::int64_t dim, bool largest) {
  return sort_or_topk_impl_(a, dim, largest, k);
}

Series argsort(const Series& a, std::int64_t dim, bool descending) {
  return sort_or_topk_impl_(a, dim, descending, /*k_or_neg1=*/-1).second;
}

Series kthvalue(const Series& a, std::int64_t k, std::int64_t dim, bool keepdim) {
  if (a.platform() != Platform::MPS) {
    fail_("mps::sorting::kthvalue: expected MPS input");
  }
  if (a.dim() <= 0) {
    fail_("mps::sorting::kthvalue: expected rank >= 1 input");
  }
  const auto nd = a.dim();
  if (dim < 0) {
    dim += nd;
  }
  if (dim < 0 || dim >= nd) {
    fail_("mps::sorting::kthvalue: dim out of range");
  }
  const auto dim_size = a.sizes()[static_cast<std::size_t>(dim)];
  if (k < 1 || k > dim_size) {
    fail_("mps::sorting::kthvalue: k out of range");
  }

  Series out = topk_with_indices(a, k, dim, /*largest=*/false).first.select(dim, k - 1);
  if (keepdim) {
    out = out.unsqueeze(dim);
  }
  return out.contiguous();
}

} // namespace pluss::codem::native::mps
