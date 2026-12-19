#include "CodeM/native/IntegerOps.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/SeriesSlim.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntime.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#include <mutex>
#include <string>

namespace pluss::codem::native::mps {
namespace {

// As the CPU loops: gcd is of the magnitudes, lcm is |a / gcd * b| with two's-complement wrap; primality is decided by
// Miller-Rabin with bases that are exact for every 64-bit value.
static const char* kShaderSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

ulong magnitude(long a) { return a < 0 ? 0ul - ulong(a) : ulong(a); }

// a, b < m < 2^63, so no sum here overflows
ulong mulmod(ulong a, ulong b, ulong m) {
  ulong r = 0;
  while (b != 0) {
    if (b & 1ul) { r += a; if (r >= m) r -= m; }
    a += a; if (a >= m) a -= m;
    b >>= 1;
  }
  return r;
}

bool is_prime(long value) {
  if (value <= 1) return false;
  const ulong n = ulong(value);
  const uint small[12] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
  for (uint i = 0; i < 12; ++i) {
    if (n % small[i] == 0) return n == small[i];
  }
  if (n < 1369) return true;
  ulong d = n - 1;
  uint s = 0;
  while ((d & 1ul) == 0) { d >>= 1; ++s; }
  for (uint i = 0; i < 12; ++i) {
    ulong x = 1, base = small[i], e = d;
    while (e != 0) {
      if (e & 1ul) x = mulmod(x, base, n);
      base = mulmod(base, base, n);
      e >>= 1;
    }
    if (x == 1 || x == n - 1) continue;
    bool composite = true;
    for (uint r = 1; r < s && composite; ++r) {
      x = mulmod(x, x, n);
      if (x == n - 1) composite = false;
    }
    if (composite) return false;
  }
  return true;
}

long least_factor(long value) {
  if (value == 0) return 0;
  const ulong x = magnitude(value);
  if (x == 1) return 1;
  if (x % 2 == 0) return 2;
  if (x % 3 == 0) return 3;
  if (is_prime(long(x))) return long(x);
  for (ulong d = 5; d <= x / d; d += 6) {
    if (x % d == 0) return long(d);
    if (x % (d + 2) == 0) return long(d + 2);
  }
  return long(x);
}

kernel void integer_op(const device long* a [[buffer(0)]],
                       const device long* b [[buffer(1)]],
                       device long* out [[buffer(2)]],
                       constant uint& op [[buffer(3)]],
                       uint i [[thread_position_in_grid]]) {
  if (op == 2) { out[i] = a[i] << b[i]; return; }
  if (op == 3) { out[i] = a[i] >> b[i]; return; }
  if (op == 4) { out[i] = is_prime(a[i]) ? 1 : 0; return; }
  if (op == 5) { out[i] = least_factor(a[i]); return; }
  const ulong ua = magnitude(a[i]), ub = magnitude(b[i]);
  ulong x = ua, y = ub;
  while (y != 0) { const ulong t = x % y; x = y; y = t; }
  if (op == 0) { out[i] = long(x); return; }
  long r = x == 0 ? 0 : long((ua / x) * ub);
  if (r < 0) r = long(0ul - ulong(r));
  out[i] = r;
}
)metal";

struct Context {
  id<MTLComputePipelineState> pipeline{nil};
  id<MTLCommandQueue> queue{nil};
  std::string error{};
};

Context& context_() {
  static Context c;
  static std::once_flag once;
  std::call_once(once, [] {
    @autoreleasepool {
      id<MTLDevice> device = shared_device_mm();
      c.queue = shared_queue_mm();
      if (device == nil || c.queue == nil) {
        c.error = runtime_error_cstr();
        return;
      }
      NSError* error = nil;
      id<MTLLibrary> library = [device newLibraryWithSource:[NSString stringWithUTF8String:kShaderSrc] options:nil error:&error];
      if (library != nil) {
        id<MTLFunction> fn = [library newFunctionWithName:@"integer_op"];
        if (fn != nil) c.pipeline = [device newComputePipelineStateWithFunction:fn error:&error];
      }
      if (c.pipeline == nil) c.error = error != nil ? [error.localizedDescription UTF8String] : "no kernel";
    }
  });
  return c;
}

}  // namespace

bool run_integer(Integer op, const Series& x, const Series& y, Series& out) {
  for (const Series* s : {&x, &y, static_cast<const Series*>(&out)}) {
    if (s->platform() != Platform::MPS || s->scalar_type() != ScalarType::Int64 || !s->is_contiguous() ||
        s->numel() != out.numel()) {
      return false;
    }
  }
  if (out.numel() == 0) return true;
  Context& c = context_();
  if (c.pipeline == nil) throw_error("integer function: Metal kernel unavailable: " + c.error);
  @autoreleasepool {
    const std::size_t bytes = static_cast<std::size_t>(out.numel()) * sizeof(std::int64_t);
    const Bound a = bind_read_mm(x, bytes);
    const Bound b = bind_read_mm(y, bytes);
    const Bound to = bind_write_mm(out, bytes);
    id<MTLCommandBuffer> commands = create_command_buffer_mm(c.queue);
    id<MTLComputeCommandEncoder> encoder = create_compute_encoder_mm(commands);
    if (a.buffer == nil || b.buffer == nil || to.buffer == nil || encoder == nil) {
      throw_error("integer function: could not prepare the Metal command");
    }
    const std::uint32_t code = static_cast<std::uint32_t>(op);
    [encoder setComputePipelineState:c.pipeline];
    set_buffer(encoder, a, 0);
    set_buffer(encoder, b, 1);
    set_buffer(encoder, to, 2);
    [encoder setBytes:&code length:sizeof(code) atIndex:3];
    const NSUInteger group = std::min<NSUInteger>(c.pipeline.maxTotalThreadsPerThreadgroup, 256);
    [encoder dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(out.numel()), 1, 1)
       threadsPerThreadgroup:MTLSizeMake(group, 1, 1)];
    [encoder endEncoding];
    submit_command_buffer_mm(commands, out.numel());
    device_wrote_mm(out, commands);
  }
  return true;
}

}  // namespace pluss::codem::native::mps
