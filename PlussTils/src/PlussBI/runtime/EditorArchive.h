#pragma once
#include <BI_tools/EditorPolicy.h>
#include <BI_tools/Json.h>
#include <parquet/file_reader.h>
#include <zip.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <memory>

namespace pluss::bi::editor::storage {
namespace fs = std::filesystem;
using Policy = EditorPolicy;

// Never use a path supplied by an archive as an output path.
struct Scratch {
  fs::path root;
  explicit Scratch(const fs::path& parent = fs::temp_directory_path()) {
    std::random_device random;
    root = parent / (".plussbi-" + std::to_string(random()) + "-" + std::to_string(random()));
    if (!fs::create_directory(root)) throw pluss::Error("Cannot create private project staging directory");
    fs::permissions(root, fs::perms::owner_all);
  }
  Scratch(const Scratch&) = delete;
  ~Scratch() { std::error_code ignored; fs::remove_all(root, ignored); }
};

inline void check_size(const fs::path& file, std::uintmax_t limit) {
  if (!fs::is_regular_file(file) || fs::file_size(file) > limit)
    throw pluss::Error("Missing or oversized project file: " + file.filename().string());
}
inline std::string read(const fs::path& path, std::size_t limit) {
  check_size(path, limit);
  const auto size = fs::file_size(path);
  if (size > limit) throw pluss::Error("Project exceeds size limit");
  std::string bytes(size, '\0');
  std::ifstream stream(path, std::ios::binary);
  if (!stream.read(bytes.data(), bytes.size()) || stream.peek() != EOF)
    throw pluss::Error("Cannot read project file");
  return bytes;
}
inline void write(const fs::path& path, std::string_view data) {
  std::ofstream stream(path, std::ios::binary);
  stream.write(data.data(), data.size());
  stream.close();
  if (!stream) throw pluss::Error("Cannot write project file");
}
inline void check_shape(std::int64_t rows, std::int64_t columns) {
  if (rows < 0 || rows > Policy::max_extract_rows() || columns <= 0 ||
      columns > Policy::max_extract_columns || rows > Policy::max_extract_cells() / columns)
    throw pluss::Error("Table exceeds workbook dimensions");
}
inline void check_parquet(const fs::path& path) {
  check_size(path, Policy::max_extract_bytes());
  const auto metadata = parquet::ParquetFileReader::OpenFile(path.string(), false)->metadata();
  check_shape(metadata->num_rows(), metadata->num_columns());
  std::int64_t remaining = Policy::max_package_bytes();
  for (int i = 0; i < metadata->num_row_groups(); ++i) {
    auto group = metadata->RowGroup(i);
    auto bytes = group->total_byte_size();
    if (bytes < 0 || bytes > remaining) throw pluss::Error("Oversized Parquet row group");
    remaining -= bytes;
  }
}
inline std::string extract_name(std::size_t index) { return "data/" + std::to_string(index) + ".parquet"; }
inline std::string manifest(std::size_t count) {
  return "{\"version\":1,\"createdBy\":\"PlussBI\",\"tables\":" + std::to_string(count) + "}";
}
using Archive = std::unique_ptr<zip_t, decltype(&zip_discard)>;
inline Archive open(const fs::path& file, int flags) {
  Archive archive(zip_open(file.string().c_str(), flags, nullptr), zip_discard);
  if (!archive) throw pluss::Error("Cannot open workbook archive");
  return archive;
}
inline void pack(const fs::path& file, const std::string& project, const std::vector<fs::path>& tables) {
  auto info = manifest(tables.size());
  auto archive = open(file, ZIP_CREATE | ZIP_EXCL);
  auto* zip = archive.get();
  auto add = [&](const std::string& name, zip_source_t* source) {
    if (!source) throw pluss::Error("Cannot read workbook entry");
    auto index = zip_file_add(zip, name.c_str(), source, ZIP_FL_ENC_UTF_8);
    if (index < 0) { zip_source_free(source); throw pluss::Error("Cannot add workbook entry"); }
    // Parquet already compresses the data. Store each entry without a second pass.
    if (zip_set_file_compression(zip, index, ZIP_CM_STORE, 0)) throw pluss::Error("Cannot store workbook entry");
  };
  add("manifest.json", zip_source_buffer(zip, info.data(), info.size(), 0));
  add("project.json", zip_source_buffer(zip, project.data(), project.size(), 0));
  std::uintmax_t total = project.size() + info.size();
  for (std::size_t i = 0; i < tables.size(); ++i) {
    check_parquet(tables[i]);
    total += fs::file_size(tables[i]);
    if (total > Policy::max_package_bytes()) throw pluss::Error("Workbook too large");
    add(extract_name(i), zip_source_file(zip, tables[i].string().c_str(), 0, 0));
  }
  if (zip_close(zip)) throw pluss::Error("Cannot finish workbook");
  archive.release();
}

inline std::string unpack(const fs::path& file, const fs::path& root) {
  check_size(file, Policy::max_package_bytes() + Policy::max_project_bytes);
  auto archive = open(file, ZIP_RDONLY | ZIP_CHECKCONS);
  auto* zip = archive.get();
  const auto count = zip_get_num_entries(zip, 0);
  constexpr int documents = 2;
  if (count < documents || count > documents + static_cast<zip_int64_t>(Policy::max_tables))
    throw pluss::Error("Invalid workbook entry count");
  std::set<std::string> expected{"manifest.json", "project.json"};
  for (int i = 0; i < count - documents; ++i) expected.insert(extract_name(i));
  fs::create_directory(root / "data");
  std::uintmax_t remaining = Policy::max_package_bytes();
  for (zip_int64_t i = 0; i < count; ++i) {
    zip_stat_t stat{};
    zip_uint8_t system{};
    zip_uint32_t attr{};
    if (zip_stat_index(zip, i, 0, &stat) || !stat.name ||
        zip_file_get_external_attributes(zip, i, 0, &system, &attr) ||
        ((attr >> 16) & 0170000) == 0120000 || stat.encryption_method != ZIP_EM_NONE)
      throw pluss::Error("Unsupported workbook entry");
    auto entry = expected.find(stat.name);
    if (entry == expected.end()) throw pluss::Error("Unexpected or duplicate workbook entry");
    auto path = root / *entry;
    expected.erase(entry);
    const auto limit = path.extension() == ".json" ? Policy::max_project_bytes : Policy::max_extract_bytes();
    if (!stat.size || stat.size > limit || stat.size > remaining || !stat.comp_size ||
        stat.comp_size > fs::file_size(file) || stat.size > stat.comp_size * Policy::max_compression_ratio)
      throw pluss::Error("Invalid workbook entry size");
    std::unique_ptr<zip_file_t, decltype(&zip_fclose)> input(zip_fopen_index(zip, i, 0), zip_fclose);
    if (!input) throw pluss::Error("Unreadable workbook entry");
    std::ofstream out(path, std::ios::binary);
    std::array<char, 64 * 1024> buffer;
    auto left = stat.size;
    for (;;) {
      const auto n = zip_fread(input.get(), buffer.data(), buffer.size());
      if (n < 0 || static_cast<zip_uint64_t>(n) > left) throw pluss::Error("Invalid workbook stream");
      if (!n) break;
      out.write(buffer.data(), n);
      left -= n;
      remaining -= n;
    }
    out.close();
    if (left || !out || zip_fclose(input.release())) throw pluss::Error("Incomplete workbook entry");
  }
  const auto info = JsonReader(read(root / "manifest.json", Policy::max_project_bytes)).parse();
  if (!info || !info->get("version") || info->get("version")->scalar != "1" ||
      !info->get("tables") || info->get("tables")->scalar != std::to_string(count - documents))
    throw pluss::Error("Unsupported workbook manifest");
  auto project = read(root / "project.json", Policy::max_project_bytes);
  auto parsed = JsonReader(project).parse();
  if (!parsed || !parsed->get("tables") || parsed->get("tables")->array.size() != count - documents)
    throw pluss::Error("Workbook table count mismatch");
  return project;
}
} // namespace pluss::bi::editor::storage
