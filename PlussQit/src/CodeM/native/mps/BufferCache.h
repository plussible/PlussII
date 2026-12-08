#pragma once

#include "CodeM/core/SeriesBase.h"
#include "CodeM/native/mps/MPSRuntime.h"

#include <cstddef>
#include <memory>

// The memory of Series on Metal. It is one Metal buffer that the CPU and the GPU both use (Apple silicon shares their
// memory), so a view is that buffer at an offset and nothing is ever copied between them. What is left to arrange is
// order: the CPU must not read what the GPU is still writing, nor write what it is still using.
namespace pluss::codem::native::mps {

// Memory for the storage of a Series on Metal. It goes back to the buffer pool when the last Series lets go of it.
std::shared_ptr<std::byte> shared_memory(std::size_t nbytes);

// Called by SeriesBase before the CPU touches the data: wait for the GPU as far as needed.
void host_reads(const SeriesBase& s);
void host_writes(const SeriesBase& s);

// Where a Series' data starts, for a kernel that is about to use its first `nbytes` bytes: an id<MTLBuffer> and the
// offset into it. device_wrote() then names the command buffer that writes.
struct Binding {
  void* buffer = nullptr;
  std::size_t offset = 0;
};
Binding bind_read(const SeriesBase& s, std::size_t nbytes);
Binding bind_write(const SeriesBase& s, std::size_t nbytes);
void device_wrote(const SeriesBase& s, void* command_buffer_handle) noexcept;

} // namespace pluss::codem::native::mps
