// Sends a pass to the backend that holds the data.

#include "axis_pass.h"

#include "plane.h"

#include <pluss/exception.h>

#include "CodeM/core/Storage.h"
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA
#include "CodeM/native/cuda/CUDARuntime.h"
#endif

#include <string>
#include <type_traits>
#include <utility>

namespace pluss::ai::detail::plane {
namespace {

using ::pluss::Series;

enum class Where { Host, Metal, CudaDevice };

Where backend_of(const Series& x) {
  if (x.platform() == ::pluss::Platform::MPS) return Where::Metal;
  if (x.platform() != ::pluss::Platform::CUDA) return Where::Host;
  if (x.storage().location() == ::pluss::codem::StorageLocation::CudaDevice) {
#if defined(PLUSS_NODEK_CUDA)
    return Where::CudaDevice;
#else
    PLUSS_FAIL("pluss::ai: this build has no CUDA kernels for resampling and padding");
#endif
  }
  // A CUDA Series whose values are held on the host is worked on there, when the CUDA runtime policy allows it.
#if defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA
  PLUSS_CHECK(::pluss::codem::native::cuda::cpu_bridge_enabled(),
              "pluss::ai: the values of this CUDA Series are on the host and the CPU bridge is disabled");
#endif
  return Where::Host;
}

#if defined(PLUSS_NODEK_CUDA)
template <class W>
cuda::HostTaps host_taps(const Taps<W>& taps) {
  return {taps.out, taps.width, taps.count.data(), taps.index.data(), taps.weight.data()};
}

void checked(const char* failure) { PLUSS_CHECK(failure == nullptr, std::string("pluss::ai: CUDA failed: ") + failure); }

template <class W>
void weigh_on_device(const Series& source, Series& target, Axis axis, const Taps<W>& taps, int precision) {
  const void* from = source.device_data();
  void* to = target.device_data();
  if constexpr (std::is_same_v<W, std::int16_t>) {
    checked(cuda::weigh(static_cast<const std::uint8_t*>(from), static_cast<std::uint8_t*>(to), axis, host_taps(taps),
                        precision));
  } else {
    checked(cuda::weigh(static_cast<const W*>(from), static_cast<W*>(to), axis, host_taps(taps)));
  }
}
#endif

template <class W>
void weigh(const Series& source, Series& target, Axis axis, const Taps<W>& taps, int precision) {
  if (target.numel() == 0) return;
  switch (backend_of(source)) {
    case Where::Metal: mps::weigh(source, target, axis, taps, precision); return;
#if defined(PLUSS_NODEK_CUDA)
    case Where::CudaDevice: weigh_on_device(source, target, axis, taps, precision); return;
#endif
    default: cpu::weigh(std::as_const(source).raw_data(), target.raw_data(), axis, taps, precision); return;
  }
}

}  // namespace

void weigh_axis(const Series& source, Series& target, Axis axis, const Taps<float>& taps) {
  weigh(source, target, axis, taps, 0);
}
void weigh_axis(const Series& source, Series& target, Axis axis, const Taps<double>& taps) {
  weigh(source, target, axis, taps, 0);
}
void weigh_axis(const Series& source, Series& target, Axis axis, const FixedTaps& taps) {
  weigh(source, target, axis, taps.taps, taps.precision);
}

void copy_axis(const Series& source, Series& target, Axis axis, const Taps<float>& taps, const std::byte* fill) {
  if (target.numel() == 0) return;
  const std::size_t item = static_cast<std::size_t>(source.itemsize());
  switch (backend_of(source)) {
    case Where::Metal: mps::copy(source, target, axis, taps, fill); return;
#if defined(PLUSS_NODEK_CUDA)
    case Where::CudaDevice:
      checked(cuda::copy(source.device_data(), target.device_data(), axis, host_taps(taps), item, fill));
      return;
#endif
    default: cpu::copy(std::as_const(source).raw_data(), target.raw_data(), axis, taps, item, fill); return;
  }
}

namespace {

// One Metal pass over both axes, where that pays. False: take the two passes.
template <class W>
bool in_one_pass(const Series& source, Series& target, std::int64_t in_h, std::int64_t in_w, const Taps<W>& across,
                 const Taps<W>& down) {
  if constexpr (std::is_same_v<W, float>) {
    if (source.platform() != ::pluss::Platform::MPS || target.numel() == 0) return false;
    const std::int64_t window = down.width * across.width;
    if (window > kOneThreadWindow && window < kGroupedWindow) return false;
    mps::weigh_window(source, target, in_h, in_w, down, across, window >= kGroupedWindow);
    return true;
  }
  return false;
}

template <class W>
Series plane_passes(const Series& input, std::shared_ptr<const Taps<W>> across, std::shared_ptr<const Taps<W>> down,
                    const char* name) {
  const std::vector<std::int64_t> shape = shape_of(input);
  const std::int64_t planes = shape[0] * shape[1];
  const std::int64_t height_in = shape[2];
  const std::int64_t width_in = shape[3];
  const std::int64_t height = down ? down->out : height_in;
  const std::int64_t width = across ? across->out : width_in;
  const ScalarType dtype = input.scalar_type();
  const ::pluss::Platform platform = input.platform();

  Series output = input.contiguous();
  Series both = across && down && platform == ::pluss::Platform::MPS
                    ? blank({shape[0], shape[1], height, width}, dtype, platform)
                    : Series();
  const bool at_once = both.defined() && in_one_pass(output, both, height_in, width_in, *across, *down);
  if (at_once) output = both;
  if (across && !at_once) {
    Series next = blank({shape[0], shape[1], height_in, width}, dtype, platform);
    weigh_axis(output, next, {planes * height_in, width_in, 1}, *across);
    output = next;
  }
  if (down && !at_once) {
    Series next = blank({shape[0], shape[1], height, width}, dtype, platform);
    weigh_axis(output, next, {planes, height_in, width}, *down);
    output = next;
  }

  if (!tape::recording_enabled() || !tape::tracks_slope(input)) return output;
  auto link = std::make_shared<tape::SourceLink>();
  link->op_name = name;
  link->parents = {input};
  link->propagate = [input, shape, planes, height_in, width_in, height, width, across, down, dtype,
                     platform](const Series& arriving) {
    Series gradient = arriving.to(dtype).contiguous();
    if (across && down && platform == ::pluss::Platform::MPS) {
      Series back = blank(shape, dtype, platform);
      if (in_one_pass(gradient, back, height, width, across->transposed(width_in), down->transposed(height_in))) {
        tape::accumulate_sensitivity(input, back);
        return;
      }
    }
    if (down) {
      Series next = blank({shape[0], shape[1], height_in, width}, dtype, platform);
      weigh_axis(gradient, next, {planes, height, width}, down->transposed(height_in));
      gradient = next;
    }
    if (across) {
      Series next = blank(shape, dtype, platform);
      weigh_axis(gradient, next, {planes * height_in, width, 1}, across->transposed(width_in));
      gradient = next;
    }
    tape::accumulate_sensitivity(input, gradient);
  };
  tape::bind_source_link(output, std::move(link));
  return output;
}

template <class T>
void max_on(const Series& source, Series& target, Series& arg, Axis axis, const Taps<float>& taps) {
  switch (backend_of(source)) {
    case Where::Metal: mps::max(source, target, arg, axis, taps); return;
#if defined(PLUSS_NODEK_CUDA)
    case Where::CudaDevice:
      checked(cuda::max(reinterpret_cast<const T*>(source.device_data()), reinterpret_cast<T*>(target.device_data()),
                        reinterpret_cast<std::int32_t*>(arg.device_data()), axis, host_taps(taps)));
      return;
#endif
    default:
      cpu::max(reinterpret_cast<const T*>(std::as_const(source).raw_data()), reinterpret_cast<T*>(target.raw_data()),
               reinterpret_cast<std::int32_t*>(arg.raw_data()), axis, taps);
  }
}

template <class T>
void collect_on(const Series& source, const Series& arg, Series& target, Axis axis, const Taps<float>& back) {
  switch (backend_of(source)) {
    case Where::Metal: mps::collect(source, arg, target, axis, back); return;
#if defined(PLUSS_NODEK_CUDA)
    case Where::CudaDevice:
      checked(cuda::collect(reinterpret_cast<const T*>(source.device_data()),
                            reinterpret_cast<const std::int32_t*>(arg.device_data()),
                            reinterpret_cast<T*>(target.device_data()), axis, host_taps(back)));
      return;
#endif
    default:
      cpu::collect(reinterpret_cast<const T*>(std::as_const(source).raw_data()),
                   reinterpret_cast<const std::int32_t*>(arg.raw_data()), reinterpret_cast<T*>(target.raw_data()), axis,
                   back);
  }
}

}  // namespace

Series weigh_plane(const Series& input, std::shared_ptr<const Taps<float>> across,
                   std::shared_ptr<const Taps<float>> down, const char* name) {
  return plane_passes(input, std::move(across), std::move(down), name);
}
Series weigh_plane(const Series& input, std::shared_ptr<const Taps<double>> across,
                   std::shared_ptr<const Taps<double>> down, const char* name) {
  return plane_passes(input, std::move(across), std::move(down), name);
}

void max_axis(const Series& source, Series& target, Series& arg, Axis axis, const Taps<float>& taps) {
  if (target.numel() == 0) return;
  if (source.scalar_type() == ScalarType::Float32) max_on<float>(source, target, arg, axis, taps);
  else max_on<double>(source, target, arg, axis, taps);
}

void collect_axis(const Series& source, const Series& arg, Series& target, Axis axis, const Taps<float>& back) {
  if (target.numel() == 0) return;
  if (source.scalar_type() == ScalarType::Float32) collect_on<float>(source, arg, target, axis, back);
  else collect_on<double>(source, arg, target, axis, back);
}

}  // namespace pluss::ai::detail::plane
