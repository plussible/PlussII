#pragma once

#include "CodeM/native/mps/BufferCache.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#if defined(__OBJC__)
#import <Metal/Metal.h>

namespace pluss::codem::native::mps {

// A Series' data as a kernel takes it. Both parts matter: a view starts part of the way into its buffer.
struct Bound {
  id<MTLBuffer> buffer = nil;
  NSUInteger offset = 0;

  Bound() = default;
  Bound(std::nullptr_t) {}                    // a slot a kernel does not use
  Bound(id<MTLBuffer> whole) : buffer(whole) {}  // a buffer used from its start
  Bound(id<MTLBuffer> data, NSUInteger start) : buffer(data), offset(start) {}
};

inline Bound bound_mm(const Binding& binding) {
  return {(__bridge id<MTLBuffer>)binding.buffer, static_cast<NSUInteger>(binding.offset)};
}

inline Bound bind_read_mm(const SeriesBase& s, std::size_t nbytes) { return bound_mm(bind_read(s, nbytes)); }
inline Bound bind_write_mm(const SeriesBase& s, std::size_t nbytes) { return bound_mm(bind_write(s, nbytes)); }

inline void set_buffer(id<MTLComputeCommandEncoder> encoder, const Bound& data, NSUInteger index) {
  [encoder setBuffer:data.buffer offset:data.offset atIndex:index];
}

// For the APIs that take a buffer without an offset (MPSGraph): the data at the start of a buffer. That is the Series'
// own buffer, or for a view further in, a copy made on the GPU. Only for reading.
id<MTLBuffer> from_start(const Bound& data, std::size_t nbytes);
// The same APIs for writing: only a Series that starts its buffer, as a freshly made one does, can be given to them.
id<MTLBuffer> at_start(const Bound& data);

inline void device_wrote_mm(const SeriesBase& s, id<MTLCommandBuffer> cb) { device_wrote(s, (__bridge void*)cb); }

} // namespace pluss::codem::native::mps
#endif
