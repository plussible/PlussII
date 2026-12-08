// The safetensors format: 8 bytes giving the length of a JSON header, the header, then the values. The header maps each
// name to its dtype, shape and byte range within the values.
#include "pluss/ai/ice/io.h"

#include "pluss/pluss.h"
#include "pluss/tils/kit/json.h"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace pluss::ai::ice::io {
namespace {

struct Entry {
  std::string dtype;
  std::vector<std::int64_t> shape;
  std::vector<std::int64_t> offsets;
};

std::map<std::string, Entry> entries_of_(const std::string& text) {
  const auto whole = [](const pluss::json::Value& list) {
    std::vector<std::int64_t> out;
    for (const auto& element : list.array()) out.push_back(element.integer());
    return out;
  };
  const pluss::json::Value header = pluss::json::read(text);
  std::map<std::string, Entry> out;
  for (const auto& [name, held] : header.object()) {
    if (name == "__metadata__") continue;
    out.emplace(name, Entry{held.at("dtype").text(), whole(held.at("shape")), whole(held.at("data_offsets"))});
  }
  return out;
}

ScalarType dtype_of_(const std::string& name, const std::string& path) {
  if (name == "F32") return ScalarType::Float32;
  if (name == "F64") return ScalarType::Float64;
  if (name == "F16") return ScalarType::Float16;
  if (name == "I64") return ScalarType::Int64;
  if (name == "I32") return ScalarType::Int32;
  if (name == "U8") return ScalarType::UInt8;
  PLUSS_FAIL("ice::io::read_safetensors: " + path + " holds " + name + " values, which are not read");
}

}  // namespace

std::map<std::string, Series> read_safetensors(const std::string& path) {
  PLUSS_CALL_GUARD();
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  PLUSS_CHECK(file.good(), "ice::io::read_safetensors: cannot read " + path);
  const auto total = static_cast<std::uint64_t>(file.tellg());
  file.seekg(0);

  unsigned char length_bytes[8] = {};
  file.read(reinterpret_cast<char*>(length_bytes), 8);
  std::uint64_t length = 0;
  for (int i = 7; i >= 0; --i) length = length * 256 + length_bytes[i];
  PLUSS_CHECK(file.good() && total >= 8 && length <= total - 8,
              "ice::io::read_safetensors: " + path + " is not a safetensors file");
  std::string header(length, '\0');
  file.read(header.data(), static_cast<std::streamsize>(length));

  std::map<std::string, Series> out;
  const std::uint64_t values = total - 8 - length;
  for (const auto& [name, entry] : entries_of_(header)) {
    Series x = pluss::series::empty(entry.shape, dtype_of_(entry.dtype, path), pluss::pCPU);
    const auto bytes = static_cast<std::uint64_t>(x.numel()) * pluss::codem::dtype_of(x.scalar_type()).itemsize;
    PLUSS_CHECK(entry.offsets.size() == 2 && entry.offsets[0] >= 0 &&
                    static_cast<std::uint64_t>(entry.offsets[1]) <= values &&
                    static_cast<std::uint64_t>(entry.offsets[1] - entry.offsets[0]) == bytes,
                "ice::io::read_safetensors: the values of " + name + " do not fit in " + path);
    file.seekg(static_cast<std::streamoff>(8 + length + static_cast<std::uint64_t>(entry.offsets[0])));
    if (bytes > 0) file.read(reinterpret_cast<char*>(x.raw_data()), static_cast<std::streamsize>(bytes));
    PLUSS_CHECK(file.good(), "ice::io::read_safetensors: " + path + " is cut short");
    out.emplace(name, std::move(x));
  }
  return out;
}

}  // namespace pluss::ai::ice::io
