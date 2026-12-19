#include "CodeM/native/mps/Stochastic.h"

#include "CodeM/core/Errors.h"
#include "CodeM/native/mps/BufferCache.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>
#include <string>
#include <vector>

namespace pluss::codem::native::mps {
namespace {

[[noreturn]] void fail_(const std::string& msg) {
  throw_error(msg);
}

std::size_t nbytes_(const Series& x) {
  return static_cast<std::size_t>(std::max<std::int64_t>(x.numel(), 0)) * static_cast<std::size_t>(x.itemsize());
}

bool stochastic_runtime_available_() noexcept { return runtime_available(); }

bool stochastic_dtype_supported_(ScalarType dtype) noexcept {
  return dtype == ScalarType::Float32;
}

// Each value comes from its own position and the seed (Philox 2x32-10), so any number of threads can fill it at once
// and a value never depends on how the work is split.
constexpr const char* kRandomSrc = R"metal(
#include <metal_stdlib>
using namespace metal;
struct Params { uint seed_lo; uint seed_hi; float a; float b; };
inline uint2 philox(uint2 ctr, uint2 key) {
  for (int i = 0; i < 10; ++i) {
    const uint hi = mulhi(0xD256D193u, ctr.x);
    const uint lo = 0xD256D193u * ctr.x;
    ctr = uint2(hi ^ key.x ^ ctr.y, lo);
    key.x += 0x9E3779B9u;
  }
  return ctr;
}
kernel void uniform_f32(device float* out [[buffer(0)]], constant Params& p [[buffer(1)]], uint gid [[thread_position_in_grid]]) {
  const uint2 r = philox(uint2(gid, 0u), uint2(p.seed_lo, p.seed_hi));
  out[gid] = p.a + (p.b - p.a) * (float(r.x >> 8) * (1.0f / 16777216.0f));
}
kernel void normal_f32(device float* out [[buffer(0)]], constant Params& p [[buffer(1)]], uint gid [[thread_position_in_grid]]) {
  const uint2 r = philox(uint2(gid, 0u), uint2(p.seed_lo, p.seed_hi));
  const float u1 = (float(r.x >> 8) + 1.0f) * (1.0f / 16777216.0f);  // in (0, 1]
  const float u2 = float(r.y >> 8) * (1.0f / 16777216.0f);
  out[gid] = p.a + p.b * sqrt(-2.0f * log(u1)) * cos(6.2831853f * u2);
}
)metal";

struct RandomParams { std::uint32_t seed_lo; std::uint32_t seed_hi; float a; float b; };

id<MTLComputePipelineState> random_pipeline_(const char* name) {
  static std::mutex guard;
  static id<MTLLibrary> library = nil;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  const std::lock_guard<std::mutex> lock(guard);
  NSError* error = nil;
  if (library == nil) {
    library = [shared_device_mm() newLibraryWithSource:[NSString stringWithUTF8String:kRandomSrc] options:nil error:&error];
    if (library == nil) fail_("mps::stochastic: could not compile the random kernels");
    made = [NSMutableDictionary new];
  }
  NSString* key = [NSString stringWithUTF8String:name];
  if (made[key] == nil) {
    id<MTLFunction> fn = [library newFunctionWithName:key];
    if (fn == nil) fail_("mps::stochastic: could not build the random kernel");
    made[key] = [shared_device_mm() newComputePipelineStateWithFunction:fn error:&error];
    if (made[key] == nil) fail_("mps::stochastic: could not build the random kernel");
  }
  return made[key];
}

Series random_stochastic_(pluss::msharp::RangeView::Int sizes,
                          ScalarType dtype,
                          const char* kernel,
                          double a,
                          double b,
                          std::uint64_t seed,
                          const char* op_name) {
  if (!stochastic_runtime_available_()) {
    fail_(std::string(op_name) + ": the Metal runtime is unavailable");
  }
  if (!stochastic_dtype_supported_(dtype)) {
    fail_(std::string(op_name) + ": currently supports float32 only");
  }
  Series out = pluss::codem::factory::empty(sizes, dtype, Platform::MPS).contiguous();
  if (out.numel() == 0) {
    return out;
  }
  if (out.numel() > 0xffffffffLL) fail_(std::string(op_name) + ": more than 2^32 elements");

  @autoreleasepool {
    id<MTLComputePipelineState> pipeline = random_pipeline_(kernel);
    const Bound out_buf = bind_write_mm(out, nbytes_(out));
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (out_buf.buffer == nil || enc == nil) fail_(std::string(op_name) + ": failed to set up the random pass");
    const RandomParams params{static_cast<std::uint32_t>(seed), static_cast<std::uint32_t>(seed >> 32),
                              static_cast<float>(a), static_cast<float>(b)};
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, out_buf, 0);
    [enc setBytes:&params length:sizeof(params) atIndex:1];
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(out.numel()), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, out.numel());
    device_wrote_mm(out, cb);
  }
  return out;
}

} // namespace

bool supports_uniform_stochastic(ScalarType dtype) noexcept {
  return stochastic_runtime_available_() && stochastic_dtype_supported_(dtype);
}

bool supports_normal_stochastic(ScalarType dtype) noexcept {
  return stochastic_runtime_available_() && stochastic_dtype_supported_(dtype);
}

Series uniform_stochastic(pluss::msharp::RangeView::Int sizes,
                          ScalarType dtype,
                          double from,
                          double to,
                          std::uint64_t seed) {
  PLUSS_CHECK(to > from, "mps::uniform_stochastic: expected to > from");
  return random_stochastic_(sizes,
                            dtype,
                            "uniform_f32",
                            from,
                            to,
                            seed,
                            "mps::uniform_stochastic");
}

Series normal_stochastic(pluss::msharp::RangeView::Int sizes,
                         ScalarType dtype,
                         double mean,
                         double std,
                         std::uint64_t seed) {
  PLUSS_CHECK(std >= 0.0, "mps::normal_stochastic: expected std >= 0");
  return random_stochastic_(sizes,
                            dtype,
                            "normal_f32",
                            mean,
                            std,
                            seed,
                            "mps::normal_stochastic");
}

} // namespace pluss::codem::native::mps
