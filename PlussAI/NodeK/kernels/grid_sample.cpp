#include <pluss/ai/grid.h>

#include <vector>

namespace pluss::ai {

using ::pluss::ScalarType;
using ::pluss::Series;

Series grid_sample(const Series& input, const Series& grid, const SampleOptions& options) {
  PLUSS_CHECK(input.defined() && input.dim() == 4, "pluss::ai::grid_sample: expected input shaped [N,C,H,W]");
  PLUSS_CHECK(grid.defined() && grid.dim() == 4 && grid.size(3) == 2 && grid.size(0) == input.size(0),
              "pluss::ai::grid_sample: expected a grid shaped [N,h,w,2] with the input's N");
  PLUSS_CHECK(::pluss::codem::dtype_of(input.scalar_type()).is_floating() && grid.platform() == input.platform(),
              "pluss::ai::grid_sample: the input must be floating point, with the grid on its platform");
  const bool nearest = options.mode == InterpolationMode::Nearest;
  PLUSS_CHECK(nearest || options.mode == InterpolationMode::Bilinear,
              "pluss::ai::grid_sample: the mode is Bilinear or Nearest");

  const std::int64_t samples = input.size(0), channels = input.size(1), height = input.size(2), width = input.size(3);
  const std::int64_t rows = grid.size(1), columns = grid.size(2), places = rows * columns;
  PLUSS_CHECK(height > 0 && width > 0, "pluss::ai::grid_sample: the input has no pixels");
  const ScalarType dtype = input.scalar_type();
  const Series flat = input.reshape({samples, channels, height * width});

  // The grid's x (axis 0) or y (axis 1) as pixel positions, [N, places].
  const auto positions = [&](std::int64_t axis, std::int64_t extent) {
    const Series g = grid.slice(3, axis, axis + 1).reshape({samples, places}).to(dtype);
    // The order of operations is chosen so that a position exactly between two pixels rounds the same way.
    const Series at = options.align_corners ? g.add(1.0).mul(static_cast<double>(extent - 1) / 2.0)
                                            : g.add(1.0).mul(static_cast<double>(extent) / 2.0).sub(0.5);
    return options.padding == SamplePadding::Border ? at.clamp(0.0, static_cast<double>(extent - 1)) : at;
  };
  const Series x = positions(0, width);
  const Series y = positions(1, height);

  const Series row_length =
      ::pluss::make_series(std::vector<std::int64_t>{width}, {1}).to(input.platform());
  // The pixels at whole positions (column, line), each times its weight; those outside the image count as zero.
  const auto pixels = [&](const Series& column, const Series& line, const Series& weight) {
    const Series inside = column.ge(0.0).to(dtype)
                              .mul(column.le(static_cast<double>(width - 1)).to(dtype))
                              .mul(line.ge(0.0).to(dtype))
                              .mul(line.le(static_cast<double>(height - 1)).to(dtype));
    const Series at = line.clamp(0.0, static_cast<double>(height - 1))
                          .to(ScalarType::Int64)
                          .mul(row_length)
                          .add(column.clamp(0.0, static_cast<double>(width - 1)).to(ScalarType::Int64));
    const Series index = at.reshape({samples, 1, places}).expand({samples, channels, places}).contiguous();
    return flat.gather(2, index).mul(weight.mul(inside).reshape({samples, 1, places}));
  };

  Series out;
  if (nearest) {
    const Series column = x.round();
    out = pixels(column, y.round(), ::pluss::series::ones_like(column));
  } else {
    const Series left = x.floor();
    const Series top = y.floor();
    const Series right_share = x.sub(left);
    const Series bottom_share = y.sub(top);
    const Series left_share = right_share.neg().add(1.0);
    const Series top_share = bottom_share.neg().add(1.0);
    out = pixels(left, top, left_share.mul(top_share))
              .add(pixels(left.add(1.0), top, right_share.mul(top_share)))
              .add(pixels(left, top.add(1.0), left_share.mul(bottom_share)))
              .add(pixels(left.add(1.0), top.add(1.0), right_share.mul(bottom_share)));
  }
  return out.reshape({samples, channels, rows, columns});
}

}  // namespace pluss::ai
