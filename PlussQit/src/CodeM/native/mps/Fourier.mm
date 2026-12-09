#include "CodeM/native/mps/Fourier.h"
#include "CodeM/native/mps/BufferCacheMM.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Series.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalPerformanceShadersGraph/MetalPerformanceShadersGraph.h>

#include <cstdint>
#include <list>
#include <mutex>
#include <vector>

namespace pluss::codem::native::mps {
namespace {

// Building and compiling a graph costs far more than running one, so the most recently used ones are kept.
constexpr std::size_t kGraphsKept = 32;

struct Shape {
  std::int64_t rows = 0;
  std::int64_t length = 0;
  bool forward = true;
  bool one_sided = false;
  bool operator==(const Shape &) const = default;
};

struct Graph {
  Shape shape{};
  MPSGraph *graph = nil;
  MPSGraphTensor *input = nil;
  MPSGraphTensor *output = nil;
};

API_AVAILABLE(macos(14.0))
Graph build_(const Shape &shape) {
  Graph out;
  out.shape = shape;
  out.graph = [[MPSGraph alloc] init];
  out.input = [out.graph placeholderWithShape:@[ @(shape.rows), @(shape.length) ]
                                     dataType:shape.one_sided ? MPSDataTypeFloat32 : MPSDataTypeComplexFloat32
                                         name:nil];
  MPSGraphFFTDescriptor *descriptor = [MPSGraphFFTDescriptor descriptor];
  descriptor.inverse = !shape.forward;
  descriptor.scalingMode = shape.forward ? MPSGraphFFTScalingModeNone : MPSGraphFFTScalingModeSize;
  out.output = shape.one_sided
                   ? [out.graph realToHermiteanFFTWithTensor:out.input axes:@[ @1 ] descriptor:descriptor name:nil]
                   : [out.graph fastFourierTransformWithTensor:out.input axes:@[ @1 ] descriptor:descriptor name:nil];
  return out;
}

API_AVAILABLE(macos(14.0))
Graph graph_for_(const Shape &shape) {
  static std::mutex mutex;
  static std::list<Graph> recent;  // newest first
  const std::lock_guard<std::mutex> lock(mutex);
  for (auto it = recent.begin(); it != recent.end(); ++it) {
    if (it->shape == shape) {
      recent.splice(recent.begin(), recent, it);
      return recent.front();
    }
  }
  recent.push_front(build_(shape));
  if (recent.size() > kGraphsKept) recent.pop_back();
  return recent.front();
}

std::size_t bytes_(const Series &s) {
  return static_cast<std::size_t>(s.numel()) * static_cast<std::size_t>(s.itemsize());
}

} // namespace

bool supports_fourier(const Series &input) noexcept {
  if (@available(macOS 14.0, *)) {
    return input.defined() && input.platform() == Platform::MPS && input.numel() > 0 &&
           (input.scalar_type() == ScalarType::Float32 || input.scalar_type() == ScalarType::Complex64) &&
           shared_device_mm() != nil && shared_queue_mm() != nil;
  }
  return false;
}

Series fourier_rows(const Series &input, bool forward, bool one_sided) {
  PLUSS_CHECK(supports_fourier(input) && input.dim() == 2 && input.is_contiguous(),
              "mps::fourier_rows: expected contiguous [rows, length] Float32 or Complex64 data on MPS");
  PLUSS_CHECK(one_sided == (input.scalar_type() == ScalarType::Float32) && (forward || !one_sided),
              "mps::fourier_rows: a one-sided transform is forward and takes real input; the others take complex");
  const Shape shape{input.size(0), input.size(1), forward, one_sided};
  const std::int64_t produced = one_sided ? shape.length / 2 + 1 : shape.length;
  Series out = pluss::codem::factory::zeros({shape.rows, produced}, ScalarType::Complex64).to(Platform::MPS).contiguous();

  if (@available(macOS 14.0, *)) {
    @autoreleasepool {
      const Graph graph = graph_for_(shape);
      const Bound in_buf = bind_read_mm(input, bytes_(input));
      const Bound out_buf = bind_write_mm(out, bytes_(out));
      PLUSS_CHECK(in_buf.buffer != nil && out_buf.buffer != nil, "mps::fourier_rows: failed to acquire device buffers");
      MPSGraphTensorData *in_data = [[MPSGraphTensorData alloc] initWithMTLBuffer:from_start(in_buf, bytes_(input))
                                                                            shape:graph.input.shape
                                                                         dataType:graph.input.dataType];
      MPSGraphTensorData *out_data = [[MPSGraphTensorData alloc] initWithMTLBuffer:at_start(out_buf)
                                                                             shape:@[ @(shape.rows), @(produced) ]
                                                                          dataType:MPSDataTypeComplexFloat32];
      PLUSS_CHECK(in_data != nil && out_data != nil, "mps::fourier_rows: failed to bind graph data");
      [graph.graph runWithMTLCommandQueue:shared_queue_mm()
                                    feeds:@{graph.input : in_data}
                         targetOperations:nil
                        resultsDictionary:@{graph.output : out_data}];
    }
  }
  device_wrote(out, nullptr);
  return out;
}

} // namespace pluss::codem::native::mps
