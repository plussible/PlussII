#pragma once

#include "pluss/pl/plusspl.h"

namespace pluss::pl::plotism::render {

std::string render_svg(const Studio& studio);
std::string render_pdf(const Studio& studio);
void save_svg(const Studio& studio, std::string_view path);
void save_pdf(const Studio& studio, std::string_view path);
// Draws the figure as pixels with no outside program; false when the file cannot be written.
bool save_png(const Studio& studio, std::string_view path, std::int64_t width, std::int64_t height, std::int64_t dpi);

} // namespace pluss::pl::plotism::render
