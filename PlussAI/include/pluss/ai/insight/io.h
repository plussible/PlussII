#pragma once

// Reading and writing JPEG, PNG, WebP, GIF and TIFF images.

#include <pluss/core.h>

#include <string>

namespace pluss::ai::insight {

// The channels a decoded image has. Unchanged keeps what the file stores.
enum class ImageReadMode { Unchanged, Gray, GrayAlpha, Rgb, Rgba };

// Decodes the bytes of an image file (a one-dimensional UInt8 Series) into [channels, height, width]. A GIF with
// several frames gives [frames, channels, height, width]; of a TIFF with several pages, the first is read. 16-bit PNG
// and TIFF files give UInt16, floating-point TIFF files Float32, everything else UInt8.
::pluss::Series decode(const ::pluss::Series& bytes, ImageReadMode mode = ImageReadMode::Unchanged);

// Reads and decodes a file.
::pluss::Series load(const std::string& path, ImageReadMode mode = ImageReadMode::Unchanged);

// Encodes a [1 or 3, height, width] UInt8 image. The result is the one-dimensional UInt8 Series of the file's bytes.
// PNG and TIFF also take UInt16 (16 bits a value), and TIFF Float32, so that what decode reads can be written back.
::pluss::Series encode_jpeg(const ::pluss::Series& image, int quality = 75);
::pluss::Series encode_png(const ::pluss::Series& image, int compression = 6);
// quality applies to the lossy form; lossless keeps every value.
::pluss::Series encode_webp(const ::pluss::Series& image, int quality = 75, bool lossless = false);
// One picture, or [frames, 1 or 3, height, width] for an animation that shows each frame for `delay` milliseconds and
// repeats. A GIF holds at most 256 colours for the whole file: with more, the nearest of 256 chosen ones is stored.
::pluss::Series encode_gif(const ::pluss::Series& image, int delay = 100);
// Deflate-compressed and lossless; compression 0 stores the values as they are.
::pluss::Series encode_tiff(const ::pluss::Series& image, int compression = 6);

// Writes an image to a .jpg, .jpeg, .png, .webp, .gif, .tif or .tiff file, chosen by the extension. quality applies to
// JPEG and WebP.
void save(const std::string& path, const ::pluss::Series& image, int quality = 75);

}  // namespace pluss::ai::insight
