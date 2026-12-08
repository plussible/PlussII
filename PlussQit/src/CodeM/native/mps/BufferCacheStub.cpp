#include "CodeM/native/mps/BufferCache.h"

#include "CodeM/core/Errors.h"

// Where there is no Metal: no Series can be on it, so only the calls made for every Series do anything, which is nothing.
namespace pluss::codem::native::mps {

std::shared_ptr<std::byte> shared_memory(std::size_t) { throw_error("MPS: this build has no Metal"); }

void host_reads(const SeriesBase&) {}
void host_writes(const SeriesBase&) {}

Binding bind_read(const SeriesBase&, std::size_t) { return {}; }
Binding bind_write(const SeriesBase&, std::size_t) { return {}; }
void device_wrote(const SeriesBase&, void*) noexcept {}

} // namespace pluss::codem::native::mps
