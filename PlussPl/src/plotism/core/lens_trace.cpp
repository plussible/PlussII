#include "pluss/pl/plusspl.h"

#include <cmath>
#include <stdexcept>

namespace pluss::pl {

Lens& Lens::look(double azimuth_deg, double elevation_deg) noexcept {
  azimuth_deg_ = azimuth_deg;
  elevation_deg_ = elevation_deg;
  return *this;
}

Lens& Lens::spin(double delta_azimuth_deg, double delta_elevation_deg) noexcept {
  azimuth_deg_ += delta_azimuth_deg;
  elevation_deg_ += delta_elevation_deg;
  return *this;
}

Lens& Lens::target_at(Vec3d target) noexcept {
  target_ = target;
  return *this;
}

Lens& Lens::up(Vec3d up_vector) noexcept {
  up_vector_ = up_vector;
  return *this;
}

Lens& Lens::project(ProjectionKind projection) noexcept {
  projection_ = projection;
  return *this;
}

Lens& Lens::view_angle(double degrees) {
  if (!(std::isfinite(degrees) && degrees > 0.0 && degrees < 180.0)) {
    PLUSS_FAIL("Lens::view_angle: the angle must be strictly between 0 and 180 degrees");
  }
  view_angle_deg_ = degrees;
  return *this;
}

Lens Lens::planar() noexcept {
  Lens lens;
  lens.azimuth_deg_ = 0.0;
  lens.elevation_deg_ = 90.0;
  lens.up_vector_ = Vec3d{0.0, 1.0, 0.0};
  lens.projection_ = ProjectionKind::Orthographic;
  return lens;
}

Lens Lens::spatial() noexcept {
  Lens lens;
  lens.azimuth_deg_ = -37.5;
  lens.elevation_deg_ = 30.0;
  lens.up_vector_ = Vec3d{0.0, 0.0, 1.0};
  lens.projection_ = ProjectionKind::Orthographic;
  return lens;
}

LightRig& LightRig::clear() noexcept {
  lights_.clear();
  return *this;
}

LightRig& LightRig::add(LightSpec light) {
  lights_.push_back(light);
  return *this;
}

LightRig& LightRig::headlight() noexcept {
  lights_.push_back(LightSpec{0.0, 0.0, LightSpace::Camera, LightStyle::Local});
  return *this;
}

LightRig& LightRig::lamp_right() noexcept {
  lights_.push_back(LightSpec{30.0, 30.0, LightSpace::Camera, LightStyle::Local});
  return *this;
}

LightRig& LightRig::lamp_left() noexcept {
  lights_.push_back(LightSpec{-30.0, 30.0, LightSpace::Camera, LightStyle::Local});
  return *this;
}

LightRig& LightRig::sun_key() noexcept {
  lights_.push_back(LightSpec{-20.0, 35.0, LightSpace::Camera, LightStyle::Infinite});
  lights_.push_back(LightSpec{120.0, 15.0, LightSpace::Camera, LightStyle::Infinite});
  return *this;
}

Trace::Trace(TraceKind kind, TracePayload payload)
    : kind_(kind), payload_(std::move(payload)) {}

Trace& Trace::label(std::string label) {
  label_ = std::move(label);
  return *this;
}

Trace& Trace::width(float width) {
  if (!(std::isfinite(width) && width > 0.0F)) {
    PLUSS_FAIL("Trace::width: width must be finite and positive");
  }
  stroke_width_ = width;
  width_explicit_ = true;
  return *this;
}

Trace& Trace::stroke(Rgba color) noexcept {
  stroke_color_ = color;
  stroke_explicit_ = true;
  return *this;
}

Trace& Trace::palette(PaletteRamp palette) {
  palette_ = std::move(palette);
  return *this;
}

Trace& Trace::color_limits(Range1d limits) {
  if (!(std::isfinite(limits.low) && std::isfinite(limits.high) && limits.high > limits.low)) {
    PLUSS_FAIL("Trace::color_limits: range must be finite and strictly increasing");
  }
  color_limits_ = limits;
  return *this;
}

Trace& Trace::shade(ShadeMode mode) noexcept {
  shade_mode_ = mode;
  return *this;
}

Trace& Trace::lighting(LightingMode mode) noexcept {
  lighting_mode_ = mode;
  return *this;
}

Trace& Trace::material(MaterialProfile profile) noexcept {
  material_profile_ = profile;
  return *this;
}

Trace& Trace::transparent(bool enable) noexcept {
  transparent_ = enable;
  return *this;
}

Trace& Trace::annotate_levels(bool enable) noexcept {
  annotate_levels_ = enable;
  return *this;
}

Trace& Trace::bubbles(double largest) {
  if (!(largest >= 0.0 && largest <= 0.5)) PLUSS_FAIL("bubbles: the largest radius must be a share of the plot from 0 to 0.5");
  bubble_share_ = largest;
  return *this;
}

Trace& Trace::point_labels(std::vector<std::string> names) {
  if (const auto* cloud = std::get_if<CloudData>(&payload_)) {
    if (!names.empty() && static_cast<std::int64_t>(names.size()) != cloud->x.numel())
      PLUSS_FAIL("point_labels: give one name for each point");
  }
  point_labels_ = std::move(names);
  return *this;
}

Trace& Trace::hole(double share) {
  if (!(share >= 0.0 && share < 1.0)) PLUSS_FAIL("hole: the share of the radius left empty must be at least 0 and below 1");
  hole_ = share;
  return *this;
}

Trace& Trace::bar_width(double share) {
  if (!(share > 0.0 && share <= 1.0)) PLUSS_FAIL("bar_width: the share of the room must be above 0 and at most 1");
  auto* columns = std::get_if<ColumnsData>(&payload_);
  if (!columns) PLUSS_FAIL("bar_width: only a columns or waterfall trace has bars");
  columns->width = share;
  return *this;
}

Trace& Trace::stepped(bool enable) {
  auto* ribbon = std::get_if<RibbonData>(&payload_);
  if (!ribbon) PLUSS_FAIL("stepped: only a ribbon (area) trace can be drawn as steps");
  ribbon->stepped = enable;
  return *this;
}

Trace& Trace::dots(bool enable) {
  auto* ribbon = std::get_if<RibbonData>(&payload_);
  if (!ribbon) PLUSS_FAIL("dots: only a ribbon (area) trace has dots on its points");
  ribbon->dots = enable;
  return *this;
}

Trace& Trace::smooth(bool enable) {
  if (!std::get_if<TrendData>(&payload_) && !std::get_if<RibbonData>(&payload_)) PLUSS_FAIL("smooth: only a line or a ribbon can be drawn as a curve");
  smooth_ = enable;
  return *this;
}

Trace& Trace::tint(bool enable) {
  if (!std::get_if<TrendData>(&payload_)) PLUSS_FAIL("tint: only a line has a space under it to tint");
  tint_ = enable;
  return *this;
}

Trace& Trace::end_tag(bool enable) {
  if (!std::get_if<TrendData>(&payload_)) PLUSS_FAIL("end_tag: only a line has an end to tag");
  end_tag_ = enable;
  return *this;
}

Trace& Trace::line_key(bool enable) noexcept {
  line_key_ = enable;
  return *this;
}

Trace& Trace::mark_labels(MarkLabels where) noexcept {
  mark_labels_ = where;
  return *this;
}

Trace& Trace::mark_text(std::function<std::string(double)> text) {
  mark_text_ = std::move(text);
  return *this;
}

Trace& Trace::hide() noexcept {
  visible_ = false;
  return *this;
}

Trace& Trace::show() noexcept {
  visible_ = true;
  return *this;
}

} // namespace pluss::pl
