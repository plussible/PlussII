#include "CodeM/native/mps/BufferCache.h"

#include "CodeM/core/Errors.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSAllocatorMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <mutex>
#include <string>
#include <unordered_map>

namespace pluss::codem::native::mps {
namespace {

// What is known about one storage's use by the GPU since the CPU last waited for it.
struct SharedState {
  id<MTLBuffer> buffer{nil};
  id<MTLCommandBuffer> writer{nil};  // the last one known to write
  bool written{false};               // bound for writing, the writer not named yet
  bool used{false};                  // bound at all
};

// Never destroyed: Series held in static variables are released after other statics are gone.
std::mutex& mu_() {
  static auto* mu = new std::mutex();
  return *mu;
}

std::unordered_map<const std::byte*, SharedState>& states_() {
  static auto* map = new std::unordered_map<const std::byte*, SharedState>();
  return *map;
}

SharedState* state_of_(const SeriesBase& s) {
  const auto found = states_().find(s.unsafe_impl()->storage().data());
  return found == states_().end() ? nullptr : &found->second;
}

bool on_metal_(const SeriesBase& s) { return s.defined() && s.platform() == Platform::MPS; }

void wait_for_writes_(SharedState& state) {
  if (state.written) {
    wait_for_all_submitted_work();
    state.used = false;
  } else if (state.writer != nil) {
    [state.writer waitUntilCompleted];
  }
  state.written = false;
  state.writer = nil;
}

Binding bind_(const SeriesBase& s, std::size_t nbytes, bool writing) {
  if (!on_metal_(s)) {
    throw_error("MPS: expected a defined Series on Metal");
  }
  std::scoped_lock lock(mu_());
  SharedState* state = state_of_(s);
  if (state == nullptr) {
    throw_error("MPS: this Series does not live in Metal memory");
  }
  const SeriesImpl* impl = s.unsafe_impl();
  const auto offset = static_cast<std::size_t>(impl->raw_data() - impl->storage().data());
  if (offset + nbytes > static_cast<std::size_t>(state->buffer.length)) {
    throw_error("MPS: a kernel asked for " + std::to_string(nbytes) + " bytes at offset " + std::to_string(offset) +
                ", beyond the Series' memory");
  }
  state->used = true;
  if (writing) state->written = true;
  return {(__bridge void*)state->buffer, offset};
}

} // namespace

std::shared_ptr<std::byte> shared_memory(std::size_t nbytes) {
  if (!runtime_available()) {
    throw_error(std::string("MPS: ") + runtime_error_cstr());
  }
  @autoreleasepool {
    id<MTLBuffer> buffer = acquire_pooled_buffer_mm(shared_device_mm(), nbytes, "series");
    if (buffer == nil) {
      throw_error("MPS: failed to allocate a Metal buffer of " + std::to_string(nbytes) + " bytes");
    }
    auto* data = reinterpret_cast<std::byte*>([buffer contents]);
    {
      std::scoped_lock lock(mu_());
      states_()[data] = SharedState{buffer};
    }
    return std::shared_ptr<std::byte>(data, [](std::byte* released) noexcept {
      @autoreleasepool {
        id<MTLBuffer> held = nil;
        {
          std::scoped_lock lock(mu_());
          const auto found = states_().find(released);
          if (found == states_().end()) return;
          held = found->second.buffer;
          states_().erase(found);
        }
        // Work that is still queued may use it, and the pool's next owner writes it from the CPU: it rejoins the pool
        // once everything committed so far has completed, without waiting here.
        defer_release_pooled_buffer_mm(held, latest_submitted_mm());
      }
    });
  }
}

void host_reads(const SeriesBase& s) {
  if (!on_metal_(s)) return;
  std::scoped_lock lock(mu_());
  if (SharedState* state = state_of_(s)) wait_for_writes_(*state);
}

void host_writes(const SeriesBase& s) {
  if (!on_metal_(s)) return;
  std::scoped_lock lock(mu_());
  SharedState* state = state_of_(s);
  if (state == nullptr) return;
  // Queued work may still be reading it: Metal does not see what the CPU writes.
  if (state->used) wait_for_all_submitted_work();
  *state = SharedState{state->buffer};
}

Binding bind_read(const SeriesBase& s, std::size_t nbytes) { return bind_(s, nbytes, false); }
Binding bind_write(const SeriesBase& s, std::size_t nbytes) { return bind_(s, nbytes, true); }

void device_wrote(const SeriesBase& s, void* command_buffer_handle) noexcept {
  if (!on_metal_(s)) return;
  std::scoped_lock lock(mu_());
  if (SharedState* state = state_of_(s)) {
    state->writer = (__bridge id<MTLCommandBuffer>)command_buffer_handle;
    state->written = false;
    state->used = true;
  }
}

id<MTLBuffer> at_start(const Bound& data) {
  if (data.offset != 0) {
    throw_error("MPS: a graph operation can only write a Series that starts its memory");
  }
  return data.buffer;
}

id<MTLBuffer> from_start(const Bound& data, std::size_t nbytes) {
  if (data.offset == 0) return data.buffer;
  // Its own buffer, not a pooled one: the work that reads it keeps it alive.
  id<MTLBuffer> copy = [shared_device_mm() newBufferWithLength:nbytes options:MTLResourceStorageModeShared];
  id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
  id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
  if (copy == nil || blit == nil) {
    throw_error("MPS: failed to copy a view for a graph operation");
  }
  [blit copyFromBuffer:data.buffer sourceOffset:data.offset toBuffer:copy destinationOffset:0 size:nbytes];
  [blit endEncoding];
  submit_command_buffer_mm(cb, static_cast<std::int64_t>(nbytes));
  return copy;
}

} // namespace pluss::codem::native::mps
