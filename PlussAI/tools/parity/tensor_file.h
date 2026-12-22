#pragma once

// A Series as a file: one text line "dtype ndim d0 d1 ..." and then the raw values. run_parity.py reads and writes the
// same layout.

#include <pluss/core.h>
#include <pluss/exception.h>

#include "CodeM/core/Series.h"

#include <fstream>
#include <string>
#include <vector>

namespace parity {

inline pluss::ScalarType dtype_of(const std::string& name) {
  if (name == "uint8") return pluss::ScalarType::UInt8;
  if (name == "uint16") return pluss::ScalarType::UInt16;
  if (name == "float32") return pluss::ScalarType::Float32;
  if (name == "float64") return pluss::ScalarType::Float64;
  if (name == "int64") return pluss::ScalarType::Int64;
  if (name == "bool") return pluss::ScalarType::Bool;
  PLUSS_FAIL("parity: unknown dtype " + name);
}

inline std::string name_of(pluss::ScalarType dtype) {
  switch (dtype) {
    case pluss::ScalarType::UInt8: return "uint8";
    case pluss::ScalarType::UInt16: return "uint16";
    case pluss::ScalarType::Float32: return "float32";
    case pluss::ScalarType::Float64: return "float64";
    case pluss::ScalarType::Int64: return "int64";
    case pluss::ScalarType::Bool: return "bool";
    default: PLUSS_FAIL("parity: dtype without a file name");
  }
}

inline pluss::Series read(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  PLUSS_CHECK(file, "parity: cannot open " + path);
  std::string dtype;
  std::int64_t rank = 0;
  file >> dtype >> rank;
  std::vector<std::int64_t> shape(static_cast<std::size_t>(rank));
  for (std::int64_t& d : shape) file >> d;
  file.get();
  pluss::Series x = pluss::codem::factory::empty(shape, dtype_of(dtype));
  file.read(reinterpret_cast<char*>(x.raw_data()), x.numel() * x.itemsize());
  PLUSS_CHECK(file, "parity: short file " + path);
  return x;
}

inline void write(const std::string& path, const pluss::Series& value) {
  const pluss::Series x = value.to(pluss::pCPU).contiguous();
  std::ofstream file(path, std::ios::binary);
  file << name_of(x.scalar_type()) << ' ' << x.dim();
  for (const std::int64_t d : x.sizes()) file << ' ' << d;
  file << '\n';
  file.write(reinterpret_cast<const char*>(x.raw_data()), x.numel() * x.itemsize());
}

}  // namespace parity
