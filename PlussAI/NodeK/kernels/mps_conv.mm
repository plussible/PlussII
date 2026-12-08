#include "NodeK/kernels/mps_conv.h"

#if defined(__APPLE__)

#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesTape.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Metal/Metal.h>
#import <MetalPerformanceShaders/MetalPerformanceShaders.h>
#import <MetalPerformanceShadersGraph/MPSGraph.h>
#import <MetalPerformanceShadersGraph/MPSGraphArithmeticOps.h>
#import <MetalPerformanceShadersGraph/MPSGraphConvolutionOps.h>
#import <MetalPerformanceShadersGraph/MPSGraphMemoryOps.h>
#import <MetalPerformanceShadersGraph/MPSGraphTensorData.h>

#include <atomic>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace pluss::ai::kernels::mps {
namespace {

struct Context {
  bool ready{false};
  id<MTLDevice> device{nil};
  id<MTLCommandQueue> queue{nil};
  std::string error{};
};

struct Conv3dGeometry {
  std::array<std::int64_t, 3> stride{1, 1, 1};
  std::array<std::int64_t, 3> padding{0, 0, 0};
  std::array<std::int64_t, 3> dilation{1, 1, 1};
  std::int64_t groups{1};
};

std::atomic<std::uint64_t>& conv3d_calls_() {
  static std::atomic<std::uint64_t> v{0};
  return v;
}

bool ieq_(const char* a, const char* b) noexcept {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    if (std::tolower(static_cast<unsigned char>(*a)) != std::tolower(static_cast<unsigned char>(*b))) return false;
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

bool parse_bool_env_(const char* key, bool fallback) noexcept {
  const char* raw = std::getenv(key);
  if (raw == nullptr || *raw == '\0') return fallback;
  if (ieq_(raw, "1") || ieq_(raw, "true") || ieq_(raw, "yes") || ieq_(raw, "on")) return true;
  if (ieq_(raw, "0") || ieq_(raw, "false") || ieq_(raw, "no") || ieq_(raw, "off")) return false;
  return fallback;
}

Context& ctx_() {
  static Context ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
    @autoreleasepool {
      ctx.device = ::pluss::codem::native::mps::shared_device_mm();
      if (ctx.device == nil) {
        ctx.error = "MPS Conv3d init failed: ";
        ctx.error += ::pluss::codem::native::mps::runtime_error_cstr();
        return;
      }
      ctx.queue = ::pluss::codem::native::mps::shared_queue_mm();
      if (ctx.queue == nil) {
        ctx.error = "MPS Conv3d init failed: no shared Metal command queue";
        return;
      }
      if (![MPSGraph instancesRespondToSelector:@selector(convolution3DWithSourceTensor:weightsTensor:descriptor:name:)]) {
        ctx.error = "MPSGraph Conv3d operator is unavailable on this OS";
        return;
      }
      ctx.ready = true;
    }
  });
  return ctx;
}

void set_reason_(std::string* reason, std::string msg) noexcept {
  if (reason) *reason = std::move(msg);
}

std::string shape_string_(const Series& s) {
  std::string out = "[";
  for (std::size_t i = 0; i < s.sizes().size(); ++i) {
    if (i) out += ",";
    out += std::to_string(s.sizes()[i]);
  }
  out += "]";
  return out;
}

bool is_zero_offset_contiguous_f32_mps_(const Series& s) noexcept {
  return s.defined() &&
      s.platform() == Platform::MPS &&
      s.scalar_type() == ScalarType::Float32 &&
      s.is_contiguous() &&
      s.storage_offset() == 0;
}

bool geometry_valid_(const Conv3dGeometry& g, std::string* reason) noexcept {
  for (int i = 0; i < 3; ++i) {
    if (g.stride[static_cast<std::size_t>(i)] <= 0) {
      set_reason_(reason, "native MPS Conv3d route requires positive stride");
      return false;
    }
    if (g.padding[static_cast<std::size_t>(i)] < 0) {
      set_reason_(reason, "native MPS Conv3d route requires non-negative padding");
      return false;
    }
    if (g.dilation[static_cast<std::size_t>(i)] <= 0) {
      set_reason_(reason, "native MPS Conv3d route requires positive dilation");
      return false;
    }
  }
  if (g.groups <= 0) {
    set_reason_(reason, "native MPS Conv3d route requires positive groups");
    return false;
  }
  return true;
}

bool validate_conv3d_(const Series& input,
                      const Series& weight,
                      const Series& bias,
                      const Conv3dGeometry& g,
                      bool require_backward,
                      std::string* reason) noexcept {
  if (!conv3d_route_enabled()) {
    set_reason_(reason, "native MPS Conv3d route is disabled");
    return false;
  }
  if (!ctx_().ready) {
    set_reason_(reason, ctx_().error);
    return false;
  }
  (void)require_backward;
  if (!geometry_valid_(g, reason)) return false;
  if (!is_zero_offset_contiguous_f32_mps_(input) || !is_zero_offset_contiguous_f32_mps_(weight)) {
    set_reason_(reason, "native MPS Conv3d route expects zero-offset contiguous float32 MPS input and weight");
    return false;
  }
  if (input.dim() != 5 || weight.dim() != 5) {
    set_reason_(reason, "native MPS Conv3d route expects input [N,C,D,H,W] and weight [O,I,D,H,W]");
    return false;
  }
  if (bias.defined()) {
    if (!is_zero_offset_contiguous_f32_mps_(bias) || bias.dim() != 1) {
      set_reason_(reason, "native MPS Conv3d route expects zero-offset contiguous float32 MPS bias [O]");
      return false;
    }
  }
  const std::int64_t in_channels = input.sizes()[1];
  const std::int64_t out_channels = weight.sizes()[0];
  const std::int64_t channels_per_group = weight.sizes()[1];
  if (in_channels % g.groups != 0 || out_channels % g.groups != 0) {
    set_reason_(reason, "native MPS Conv3d route channel count must be divisible by groups");
    return false;
  }
  if (channels_per_group * g.groups != in_channels) {
    set_reason_(reason, "native MPS Conv3d route weight input channel mismatch");
    return false;
  }
  if (bias.defined() && bias.sizes()[0] != out_channels) {
    set_reason_(reason, "native MPS Conv3d route bias shape mismatch");
    return false;
  }
  for (int i = 0; i < 3; ++i) {
    const std::int64_t input_extent = input.sizes()[static_cast<std::size_t>(i + 2)];
    const std::int64_t kernel_extent = weight.sizes()[static_cast<std::size_t>(i + 2)];
    const std::int64_t padded = input_extent + 2 * g.padding[static_cast<std::size_t>(i)];
    const std::int64_t effective = g.dilation[static_cast<std::size_t>(i)] * (kernel_extent - 1) + 1;
    if (kernel_extent <= 0 || padded < effective) {
      set_reason_(reason, "native MPS Conv3d route kernel larger than padded input");
      return false;
    }
  }
  return true;
}

NSUInteger byte_count_(const Series& s) {
  return static_cast<NSUInteger>(s.numel() * static_cast<std::int64_t>(sizeof(float)));
}

MPSShape* mps_shape_(pluss::msharp::RangeView::Int sizes) {
  NSMutableArray<NSNumber*>* shape = [NSMutableArray arrayWithCapacity:sizes.size()];
  for (const auto d : sizes) {
    [shape addObject:@(static_cast<NSInteger>(d))];
  }
  return shape;
}

std::vector<std::int64_t> sizes_vector_(const Series& s) {
  std::vector<std::int64_t> out;
  out.reserve(s.sizes().size());
  for (const auto v : s.sizes()) out.push_back(v);
  return out;
}

MPSGraphTensorData* tensor_data_for_read_(const Series& s, MPSShape* shape, id<MTLDevice> device, const char* op) {
  const ::pluss::codem::native::mps::Bound buf = ::pluss::codem::native::mps::bind_read_mm(s, byte_count_(s));
  if (buf.buffer == nil) {
    ::pluss::throw_error(std::string(op) + ": failed to acquire input Metal buffer");
  }
  return [[MPSGraphTensorData alloc] initWithMTLBuffer: ::pluss::codem::native::mps::from_start(buf, byte_count_(s)) shape:shape dataType:MPSDataTypeFloat32];
}

MPSGraphTensorData* tensor_data_for_write_(const Series& s, MPSShape* shape, id<MTLDevice> device, const char* op) {
  const ::pluss::codem::native::mps::Bound buf = ::pluss::codem::native::mps::bind_write_mm(s, byte_count_(s));
  if (buf.buffer == nil) {
    ::pluss::throw_error(std::string(op) + ": failed to acquire output Metal buffer");
  }
  return [[MPSGraphTensorData alloc] initWithMTLBuffer: ::pluss::codem::native::mps::at_start(buf) shape:shape dataType:MPSDataTypeFloat32];
}

void fill_conv3d_desc_(MPSGraphConvolution3DOpDescriptor* desc, const Conv3dGeometry& g) {
  desc.strideInX = static_cast<NSUInteger>(g.stride[2]);
  desc.strideInY = static_cast<NSUInteger>(g.stride[1]);
  desc.strideInZ = static_cast<NSUInteger>(g.stride[0]);
  desc.dilationRateInX = static_cast<NSUInteger>(g.dilation[2]);
  desc.dilationRateInY = static_cast<NSUInteger>(g.dilation[1]);
  desc.dilationRateInZ = static_cast<NSUInteger>(g.dilation[0]);
  desc.paddingStyle = MPSGraphPaddingStyleExplicit;
  desc.paddingLeft = static_cast<NSUInteger>(g.padding[2]);
  desc.paddingRight = static_cast<NSUInteger>(g.padding[2]);
  desc.paddingTop = static_cast<NSUInteger>(g.padding[1]);
  desc.paddingBottom = static_cast<NSUInteger>(g.padding[1]);
  desc.paddingFront = static_cast<NSUInteger>(g.padding[0]);
  desc.paddingBack = static_cast<NSUInteger>(g.padding[0]);
  desc.dataLayout = static_cast<MPSGraphTensorNamedDataLayout>(7L);
  desc.weightsLayout = static_cast<MPSGraphTensorNamedDataLayout>(9L);
  desc.groups = static_cast<NSUInteger>(g.groups);
}

std::vector<std::int64_t> conv3d_output_sizes_(const Series& input, const Series& weight, const Conv3dGeometry& g) {
  std::vector<std::int64_t> out{input.sizes()[0], weight.sizes()[0], 0, 0, 0};
  for (int i = 0; i < 3; ++i) {
    const std::int64_t input_extent = input.sizes()[static_cast<std::size_t>(i + 2)];
    const std::int64_t kernel_extent = weight.sizes()[static_cast<std::size_t>(i + 2)];
    const std::int64_t effective = g.dilation[static_cast<std::size_t>(i)] * (kernel_extent - 1) + 1;
    out[static_cast<std::size_t>(i + 2)] =
        (input_extent + 2 * g.padding[static_cast<std::size_t>(i)] - effective) / g.stride[static_cast<std::size_t>(i)] + 1;
  }
  return out;
}

// 2-D convolution. A graph is built once for each shape and geometry, and encoded on the shared queue without waiting.

enum class Conv2dPass { Forward, ForwardWithBias, ToInput, ToWeight };

}  // namespace
}  // namespace pluss::ai::kernels::mps

// What a built graph takes (in the order given to run_graph_) and gives.
@interface PlussConv2dGraph : NSObject
@property(nonatomic, strong) MPSGraph* graph;
@property(nonatomic, strong) NSArray<MPSGraphTensor*>* inputs;
@property(nonatomic, strong) MPSGraphTensor* output;
@end
@implementation PlussConv2dGraph
@end

namespace pluss::ai::kernels::mps {
namespace {

using ::pluss::ai::detail::conv::Geometry2d;
namespace runtime = ::pluss::codem::native::mps;

// The shape of the output convolved from [N,C,H,W] and [O,C/groups,kh,kw].
std::vector<std::int64_t> conv2d_sizes_(const std::vector<std::int64_t>& input, const std::vector<std::int64_t>& weight,
                                        const Geometry2d& g) {
  const auto extent = [&](int axis) {
    return (input[axis + 2] + 2 * g.padding[axis] - g.dilation[axis] * (weight[axis + 2] - 1) - 1) / g.stride[axis] + 1;
  };
  return {input[0], weight[0], extent(0), extent(1)};
}

PlussConv2dGraph* conv2d_graph_(Conv2dPass pass, const std::vector<std::int64_t>& input,
                                const std::vector<std::int64_t>& weight, const Geometry2d& g) {
  static std::mutex guard;
  static NSMutableDictionary<NSString*, PlussConv2dGraph*>* made = [NSMutableDictionary new];
  NSMutableString* key = [NSMutableString stringWithFormat:@"%d", static_cast<int>(pass)];
  for (const auto& list : {input, weight}) {
    for (const std::int64_t v : list) [key appendFormat:@",%lld", static_cast<long long>(v)];
  }
  for (const std::int64_t v : {g.stride[0], g.stride[1], g.padding[0], g.padding[1], g.dilation[0], g.dilation[1], g.groups}) {
    [key appendFormat:@",%lld", static_cast<long long>(v)];
  }
  const std::lock_guard<std::mutex> lock(guard);
  PlussConv2dGraph* built = made[key];
  if (built != nil) return built;

  built = [PlussConv2dGraph new];
  MPSGraph* graph = [[MPSGraph alloc] init];
  built.graph = graph;
  MPSGraphConvolution2DOpDescriptor* desc = [MPSGraphConvolution2DOpDescriptor
      descriptorWithStrideInX:static_cast<NSUInteger>(g.stride[1])
                    strideInY:static_cast<NSUInteger>(g.stride[0])
              dilationRateInX:static_cast<NSUInteger>(g.dilation[1])
              dilationRateInY:static_cast<NSUInteger>(g.dilation[0])
                       groups:static_cast<NSUInteger>(g.groups)
                  paddingLeft:static_cast<NSUInteger>(g.padding[1])
                 paddingRight:static_cast<NSUInteger>(g.padding[1])
                   paddingTop:static_cast<NSUInteger>(g.padding[0])
                paddingBottom:static_cast<NSUInteger>(g.padding[0])
                 paddingStyle:MPSGraphPaddingStyleExplicit
                   dataLayout:MPSGraphTensorNamedDataLayoutNCHW
                weightsLayout:MPSGraphTensorNamedDataLayoutOIHW];
  const std::vector<std::int64_t> output = conv2d_sizes_(input, weight, g);
  const auto place = [&](const std::vector<std::int64_t>& sizes, NSString* name) {
    return [graph placeholderWithShape:mps_shape_(sizes) dataType:MPSDataTypeFloat32 name:name];
  };
  if (pass == Conv2dPass::Forward || pass == Conv2dPass::ForwardWithBias) {
    MPSGraphTensor* x = place(input, @"input");
    MPSGraphTensor* w = place(weight, @"weight");
    MPSGraphTensor* y = [graph convolution2DWithSourceTensor:x weightsTensor:w descriptor:desc name:nil];
    if (pass == Conv2dPass::ForwardWithBias) {
      MPSGraphTensor* b = place({1, output[1], 1, 1}, @"bias");
      y = [graph additionWithPrimaryTensor:y secondaryTensor:b name:nil];
      built.inputs = @[ x, w, b ];
    } else {
      built.inputs = @[ x, w ];
    }
    built.output = y;
  } else if (pass == Conv2dPass::ToInput) {
    MPSGraphTensor* d = place(output, @"arriving");
    MPSGraphTensor* w = place(weight, @"weight");
    built.output = [graph convolution2DDataGradientWithIncomingGradientTensor:d
                                                                weightsTensor:w
                                                                  outputShape:mps_shape_(input)
                                                 forwardConvolutionDescriptor:desc
                                                                         name:nil];
    built.inputs = @[ d, w ];
  } else {
    MPSGraphTensor* d = place(output, @"arriving");
    MPSGraphTensor* x = place(input, @"input");
    built.output = [graph convolution2DWeightsGradientWithIncomingGradientTensor:d
                                                                    sourceTensor:x
                                                                     outputShape:mps_shape_(weight)
                                                    forwardConvolutionDescriptor:desc
                                                                            name:nil];
    built.inputs = @[ d, x ];
  }
  made[key] = built;
  return built;
}

// A Series the graph can read straight from its buffer.
Series plain_(const Series& s) {
  return s.is_contiguous() && s.storage_offset() == 0 ? s : s.clone().contiguous();
}

void run_graph_(PlussConv2dGraph* built, const std::vector<Series>& values, Series& target) {
  @autoreleasepool {
    auto& c = ctx_();
    NSMutableDictionary<MPSGraphTensor*, MPSGraphTensorData*>* feeds = [NSMutableDictionary new];
    for (std::size_t i = 0; i < values.size(); ++i) {
      MPSGraphTensor* slot = built.inputs[i];
      feeds[slot] = tensor_data_for_read_(values[i], mps_shape_(values[i].sizes()), c.device, "pluss::ai::conv");
    }
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* results = @{
      built.output : tensor_data_for_write_(target, mps_shape_(target.sizes()), c.device, "pluss::ai::conv")
    };
    MPSCommandBuffer* commands =
        [MPSCommandBuffer commandBufferWithCommandBuffer:runtime::create_command_buffer_mm(c.queue)];
    [built.graph encodeToCommandBuffer:commands feeds:feeds targetOperations:nil resultsDictionary:results executionDescriptor:nil];
    // The graph may have committed part of the work and moved to a new buffer; the last one is the one to wait for.
    id<MTLCommandBuffer> last = commands.commandBuffer;
    runtime::submit_command_buffer_mm(last, target.numel());
    runtime::device_wrote_mm(target, last);
  }
}

}  // namespace

Series conv2d(const Series& input, const Series& weight, const Series& bias, const Geometry2d& geometry) {
  namespace tape = ::pluss::codem::series_tape;
  PLUSS_CHECK(ctx_().ready, "pluss::ai::conv: MPS is unavailable: " + ctx_().error);
  PLUSS_CHECK(input.scalar_type() == ScalarType::Float32, "pluss::ai::conv: MPS has no Float64");
  const Series x = plain_(input);
  const Series w = plain_(weight);
  const std::vector<std::int64_t> in_sizes = sizes_vector_(x);
  const std::vector<std::int64_t> w_sizes = sizes_vector_(w);
  const std::vector<std::int64_t> out_sizes = conv2d_sizes_(in_sizes, w_sizes, geometry);
  Series output = pluss::series::empty(out_sizes, ScalarType::Float32, Platform::MPS);
  if (output.numel() > 0) {
    if (bias.defined()) {
      const Series b = plain_(bias.reshape({1, bias.size(0), 1, 1}));
      run_graph_(conv2d_graph_(Conv2dPass::ForwardWithBias, in_sizes, w_sizes, geometry), {x, w, b}, output);
    } else {
      run_graph_(conv2d_graph_(Conv2dPass::Forward, in_sizes, w_sizes, geometry), {x, w}, output);
    }
  }

  const bool recording = tape::recording_enabled() &&
                         (tape::tracks_slope(input) || tape::tracks_slope(weight) ||
                          (bias.defined() && tape::tracks_slope(bias)));
  if (!recording) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = "conv2d";
  link->parents = {input, weight};
  if (bias.defined()) link->parents.push_back(bias);
  link->propagate = [input, weight, bias, x, w, in_sizes, w_sizes, geometry](const Series& arriving) {
    const Series from = plain_(arriving.to(ScalarType::Float32));
    if (tape::tracks_slope(input)) {
      Series gradient = pluss::series::empty(in_sizes, ScalarType::Float32, Platform::MPS);
      run_graph_(conv2d_graph_(Conv2dPass::ToInput, in_sizes, w_sizes, geometry), {from, w}, gradient);
      tape::accumulate_sensitivity(input, gradient);
    }
    if (tape::tracks_slope(weight)) {
      Series gradient = pluss::series::empty(w_sizes, ScalarType::Float32, Platform::MPS);
      run_graph_(conv2d_graph_(Conv2dPass::ToWeight, in_sizes, w_sizes, geometry), {from, x}, gradient);
      tape::accumulate_sensitivity(weight, gradient);
    }
    if (bias.defined() && tape::tracks_slope(bias)) {
      tape::accumulate_sensitivity(bias, from.sum(0).sum(1).sum(1));
    }
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

Series conv_transpose2d(const Series& input, const Series& weight, std::array<std::int64_t, 2> size,
                        const Geometry2d& geometry) {
  namespace tape = ::pluss::codem::series_tape;
  PLUSS_CHECK(ctx_().ready, "pluss::ai::conv_transpose2d: MPS is unavailable: " + ctx_().error);
  PLUSS_CHECK(input.scalar_type() == ScalarType::Float32, "pluss::ai::conv_transpose2d: MPS has no Float64");
  const Series x = plain_(input);
  const Series w = plain_(weight);
  const std::vector<std::int64_t> x_sizes = sizes_vector_(x);
  const std::vector<std::int64_t> w_sizes = sizes_vector_(w);
  // The convolution this is the transpose of takes these sizes to x's.
  const std::vector<std::int64_t> out_sizes{x_sizes[0], geometry.groups * w_sizes[1], size[0], size[1]};
  Series output = pluss::series::empty(out_sizes, ScalarType::Float32, Platform::MPS);
  if (output.numel() > 0) {
    run_graph_(conv2d_graph_(Conv2dPass::ToInput, out_sizes, w_sizes, geometry), {x, w}, output);
  }

  const bool recording = tape::recording_enabled() && (tape::tracks_slope(input) || tape::tracks_slope(weight));
  if (!recording) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = "conv_transpose2d";
  link->parents = {input, weight};
  link->propagate = [input, weight, x, w, x_sizes, w_sizes, out_sizes, geometry](const Series& arriving) {
    const Series from = plain_(arriving.to(ScalarType::Float32));
    if (tape::tracks_slope(input)) {
      Series gradient = pluss::series::empty(x_sizes, ScalarType::Float32, Platform::MPS);
      run_graph_(conv2d_graph_(Conv2dPass::Forward, out_sizes, w_sizes, geometry), {from, w}, gradient);
      tape::accumulate_sensitivity(input, gradient);
    }
    if (tape::tracks_slope(weight)) {
      Series gradient = pluss::series::empty(w_sizes, ScalarType::Float32, Platform::MPS);
      run_graph_(conv2d_graph_(Conv2dPass::ToWeight, out_sizes, w_sizes, geometry), {x, from}, gradient);
      tape::accumulate_sensitivity(weight, gradient);
    }
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

namespace {

Series run_conv3d_backward_input_(const std::vector<std::int64_t>& input_sizes,
                                  const Series& grad_output,
                                  const Series& weight,
                                  const Conv3dGeometry& g) {
  auto& c = ctx_();
  Series grad_input = pluss::series::empty(input_sizes, ScalarType::Float32, Platform::MPS).contiguous();
  @autoreleasepool {
    MPSGraph* graph = [[MPSGraph alloc] init];
    MPSShape* grad_shape = mps_shape_(grad_output.sizes());
    MPSShape* weight_shape = mps_shape_(weight.sizes());
    MPSShape* input_shape = mps_shape_(input_sizes);
    MPSGraphTensor* grad_t = [graph placeholderWithShape:grad_shape dataType:MPSDataTypeFloat32 name:@"grad_output"];
    MPSGraphTensor* weight_t = [graph placeholderWithShape:weight_shape dataType:MPSDataTypeFloat32 name:@"weight"];
    MPSGraphConvolution3DOpDescriptor* desc = [MPSGraphConvolution3DOpDescriptor new];
    fill_conv3d_desc_(desc, g);
    MPSGraphTensor* grad_input_t =
        [graph convolution3DDataGradientWithIncomingGradientTensor:grad_t
                                                     weightsTensor:weight_t
                                                       outputShape:input_shape
                                      forwardConvolutionDescriptor:desc
                                                              name:@"pluss_conv3d_grad_input"];
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* feeds = @{
      grad_t : tensor_data_for_read_(grad_output, grad_shape, c.device, "mps::conv3d_backward_input"),
      weight_t : tensor_data_for_read_(weight, weight_shape, c.device, "mps::conv3d_backward_input"),
    };
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* results = @{
      grad_input_t : tensor_data_for_write_(grad_input, input_shape, c.device, "mps::conv3d_backward_input"),
    };
    [graph runWithMTLCommandQueue:c.queue feeds:feeds targetOperations:nil resultsDictionary:results];
  }
  ::pluss::codem::native::mps::device_wrote(grad_input, nullptr);
  return grad_input;
}

Series run_conv3d_backward_weight_(const std::vector<std::int64_t>& weight_sizes,
                                   const Series& grad_output,
                                   const Series& input,
                                   const Conv3dGeometry& g) {
  auto& c = ctx_();
  Series grad_weight = pluss::series::empty(weight_sizes, ScalarType::Float32, Platform::MPS).contiguous();
  @autoreleasepool {
    MPSGraph* graph = [[MPSGraph alloc] init];
    MPSShape* grad_shape = mps_shape_(grad_output.sizes());
    MPSShape* input_shape = mps_shape_(input.sizes());
    MPSShape* weight_shape = mps_shape_(weight_sizes);
    MPSGraphTensor* grad_t = [graph placeholderWithShape:grad_shape dataType:MPSDataTypeFloat32 name:@"grad_output"];
    MPSGraphTensor* input_t = [graph placeholderWithShape:input_shape dataType:MPSDataTypeFloat32 name:@"input"];
    MPSGraphConvolution3DOpDescriptor* desc = [MPSGraphConvolution3DOpDescriptor new];
    fill_conv3d_desc_(desc, g);
    MPSGraphTensor* grad_weight_t =
        [graph convolution3DWeightsGradientWithIncomingGradientTensor:grad_t
                                                         sourceTensor:input_t
                                                          outputShape:weight_shape
                                         forwardConvolutionDescriptor:desc
                                                                 name:@"pluss_conv3d_grad_weight"];
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* feeds = @{
      grad_t : tensor_data_for_read_(grad_output, grad_shape, c.device, "mps::conv3d_backward_weight"),
      input_t : tensor_data_for_read_(input, input_shape, c.device, "mps::conv3d_backward_weight"),
    };
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* results = @{
      grad_weight_t : tensor_data_for_write_(grad_weight, weight_shape, c.device, "mps::conv3d_backward_weight"),
    };
    [graph runWithMTLCommandQueue:c.queue feeds:feeds targetOperations:nil resultsDictionary:results];
  }
  ::pluss::codem::native::mps::device_wrote(grad_weight, nullptr);
  return grad_weight;
}

Series run_conv3d_(const Series& input, const Series& weight, const Series& bias, const Conv3dGeometry& g) {
  auto& c = ctx_();
  const std::vector<std::int64_t> out_sizes = conv3d_output_sizes_(input, weight, g);
  Series output = pluss::series::empty(out_sizes, ScalarType::Float32, Platform::MPS).contiguous();
  @autoreleasepool {
    MPSGraph* graph = [[MPSGraph alloc] init];
    MPSShape* input_shape = mps_shape_(input.sizes());
    MPSShape* weight_shape = mps_shape_(weight.sizes());
    MPSShape* output_shape = mps_shape_(out_sizes);

    MPSGraphTensor* input_t = [graph placeholderWithShape:input_shape dataType:MPSDataTypeFloat32 name:@"input"];
    MPSGraphTensor* weight_t = [graph placeholderWithShape:weight_shape dataType:MPSDataTypeFloat32 name:@"weight"];
    MPSGraphConvolution3DOpDescriptor* desc = [MPSGraphConvolution3DOpDescriptor new];
    fill_conv3d_desc_(desc, g);
    MPSGraphTensor* output_t = [graph convolution3DWithSourceTensor:input_t
                                                      weightsTensor:weight_t
                                                         descriptor:desc
                                                               name:@"pluss_conv3d"];

    MPSGraphTensor* bias_t = nil;
    Series bias_shaped = pluss::series::undefined();
    MPSShape* bias_shape = nil;
    if (bias.defined()) {
      bias_shaped = bias.reshape({1, bias.sizes()[0], 1, 1, 1}).contiguous();
      bias_shape = mps_shape_(bias_shaped.sizes());
      bias_t = [graph placeholderWithShape:bias_shape dataType:MPSDataTypeFloat32 name:@"bias"];
      output_t = [graph additionWithPrimaryTensor:output_t secondaryTensor:bias_t name:@"pluss_conv3d_bias"];
    }

    NSMutableDictionary<MPSGraphTensor*, MPSGraphTensorData*>* feeds = [@{
      input_t : tensor_data_for_read_(input, input_shape, c.device, "mps::conv3d"),
      weight_t : tensor_data_for_read_(weight, weight_shape, c.device, "mps::conv3d"),
    } mutableCopy];
    if (bias.defined()) {
      [feeds setObject:tensor_data_for_read_(bias_shaped, bias_shape, c.device, "mps::conv3d") forKey:bias_t];
    }
    NSDictionary<MPSGraphTensor*, MPSGraphTensorData*>* results = @{
      output_t : tensor_data_for_write_(output, output_shape, c.device, "mps::conv3d"),
    };
    [graph runWithMTLCommandQueue:c.queue feeds:feeds targetOperations:nil resultsDictionary:results];
  }
  ::pluss::codem::native::mps::device_wrote(output, nullptr);
  conv3d_calls_().fetch_add(1, std::memory_order_relaxed);

  const bool should_link =
      ::pluss::codem::series_tape::recording_enabled() &&
      (::pluss::codem::series_tape::tracks_slope(input) ||
       ::pluss::codem::series_tape::tracks_slope(weight) ||
       (bias.defined() && ::pluss::codem::series_tape::tracks_slope(bias)));
  if (should_link) {
    auto link = std::make_shared<::pluss::codem::series_tape::SourceLink>();
    link->op_name = "mps_conv3d";
    link->parents = {input, weight};
    if (bias.defined()) link->parents.push_back(bias);
    link->propagate = [input, weight, bias, g](const Series& sens) {
      const Series grad_output = sens.contiguous();
      if (::pluss::codem::series_tape::tracks_slope(input)) {
        ::pluss::codem::series_tape::accumulate_sensitivity(
            input,
            run_conv3d_backward_input_(sizes_vector_(input), grad_output, weight, g));
      }
      if (::pluss::codem::series_tape::tracks_slope(weight)) {
        ::pluss::codem::series_tape::accumulate_sensitivity(
            weight,
            run_conv3d_backward_weight_(sizes_vector_(weight), grad_output, input, g));
      }
      if (bias.defined() && ::pluss::codem::series_tape::tracks_slope(bias)) {
        Series grad_bias = grad_output.sum(0).sum(1).sum(1).sum(1).contiguous();
        ::pluss::codem::series_tape::accumulate_sensitivity(bias, grad_bias);
      }
    };
    ::pluss::codem::series_tape::bind_source_link(output, std::move(link));
  }
  return output;
}

} // namespace

bool conv3d_route_enabled() noexcept {
  return parse_bool_env_("PLUSS_MPS_CONV3D_ROUTE", true);
}

bool conv3d_route_strict() noexcept {
  return parse_bool_env_("PLUSS_MPS_CONV3D_ROUTE_STRICT", false);
}

bool conv3d_route_ready() noexcept {
  return ctx_().ready;
}

std::uint64_t conv3d_native_call_count() noexcept {
  return conv3d_calls_().load(std::memory_order_relaxed);
}

bool supports_conv3d(const Series& input,
                     const Series& weight,
                     const Series& bias,
                     std::array<std::int64_t, 3> stride,
                     std::array<std::int64_t, 3> padding,
                     std::array<std::int64_t, 3> dilation,
                     std::int64_t groups,
                     bool require_backward,
                     std::string* reason) noexcept {
  return validate_conv3d_(input, weight, bias, Conv3dGeometry{stride, padding, dilation, groups}, require_backward, reason);
}

std::optional<Series> try_conv3d(const Series& input,
                                 const Series& weight,
                                 const Series& bias,
                                 std::array<std::int64_t, 3> stride,
                                 std::array<std::int64_t, 3> padding,
                                 std::array<std::int64_t, 3> dilation,
                                 std::int64_t groups,
                                 bool require_backward) {
  const Conv3dGeometry g{stride, padding, dilation, groups};
  std::string reason;
  if (!validate_conv3d_(input, weight, bias, g, require_backward, &reason)) {
    if (conv3d_route_strict() && input.defined() && input.platform() == Platform::MPS) {
      ::pluss::throw_error("mps::conv3d: native route unavailable: " + reason);
    }
    return std::nullopt;
  }
  return run_conv3d_(input, weight, bias, g);
}

} // namespace pluss::ai::kernels::mps

#endif
