// Times PlussMic Shelf and DataFrame calls on inputs that pandas reads from the same files, and writes each result
// so the Python side can compare the numbers. Usage: bench <folder> <rows> <repeats>
#include <pluss/pluss.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using pluss::table::DataFrame;
using pluss::table::Shelf;
using Columns = std::vector<std::pair<std::string, std::vector<double>>>;

static std::string folder;
static std::int64_t repeats = 5;
static std::ofstream timings;
static std::string only = "all";  // run one family, or all
static bool want(const char* family) { return only == "all" || only == family; }

template <typename T>
static std::vector<T> read_bin(const std::string& name, std::int64_t n) {
  std::vector<T> out(static_cast<std::size_t>(n));
  std::ifstream in(folder + "/" + name, std::ios::binary);
  in.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size() * sizeof(T)));
  return out;
}

static std::vector<double> to_vec(const Shelf& s) {
  const auto values = s.as_series().to(pluss::codem::ScalarType::Float64).host<double>();
  std::vector<double> out(values.begin(), values.end());
  const auto nulls = s.isnull().as_series().host<bool>();
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (nulls[i]) out[i] = std::nan("");
  }
  return out;
}

static Columns frame_cols(const DataFrame& df) {
  Columns out;
  for (const auto& name : df.features()) {
    const auto shelf = df.features(name);
    if (shelf.kind() == pluss::table::ShelfKind::Series) out.emplace_back(name, to_vec(shelf));
  }
  return out;
}

// Text results are compared through a checksum of each string (crc32 of its bytes plus 2^32 times its length modulo 4096), which both sides compute.
static double text_code(std::string_view text) {
  static const auto table = [] {
    std::array<std::uint32_t, 256> t{};
    for (std::uint32_t i = 0; i < 256; ++i) {
      std::uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1U) ? (0xEDB88320U ^ (c >> 1)) : (c >> 1);
      t[i] = c;
    }
    return t;
  }();
  std::uint32_t crc = 0xFFFFFFFFU;
  for (const unsigned char ch : text) crc = table[(crc ^ ch) & 0xFFU] ^ (crc >> 8);
  crc ^= 0xFFFFFFFFU;
  return static_cast<double>(crc) + 4294967296.0 * static_cast<double>(text.size() % 4096);
}

static std::vector<double> text_vec(const Shelf& s) {
  if (s.kind() != pluss::table::ShelfKind::Note) return to_vec(s);
  const auto& note = s.as_note();
  const auto nulls = s.isnull().as_series().host<bool>();
  std::vector<double> out(static_cast<std::size_t>(s.size()));
  for (std::int64_t i = 0; i < s.size(); ++i) {
    out[static_cast<std::size_t>(i)] = nulls[static_cast<std::size_t>(i)] ? std::nan("") : text_code(note.at(i));
  }
  return out;
}

static Columns text_cols(const DataFrame& df) {
  Columns out;
  for (const auto& name : df.features()) out.emplace_back(name, text_vec(df.features(name)));
  return out;
}

static Columns per_feature(const Shelf& reduced) {
  const auto values = to_vec(reduced);
  return Columns{{"a", {values[0]}}, {"b", {values[1]}}};
}

static void save(const std::string& group, const std::string& op, const Columns& cols) {
  std::ofstream out(folder + "/pluss_" + group + "_" + op + ".bin", std::ios::binary);
  std::int64_t nc = static_cast<std::int64_t>(cols.size());
  out.write(reinterpret_cast<const char*>(&nc), sizeof(nc));
  for (const auto& [name, v] : cols) {
    std::int64_t len = static_cast<std::int64_t>(name.size());
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    out.write(name.data(), len);
    std::int64_t n = static_cast<std::int64_t>(v.size());
    out.write(reinterpret_cast<const char*>(&n), sizeof(n));
    out.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(double)));
  }
}

// Times only the call itself (`make`). Turning its result into host numbers (`extract`) happens afterwards and is not timed.
template <typename Make, typename Extract>
static void run_with(const std::string& group, const std::string& op, Make make, Extract extract) {
  try {
    const Columns result = extract(make());  // warm-up, and the result that is compared
    std::vector<double> ms;
    for (std::int64_t r = 0; r < repeats; ++r) {
      const auto t0 = std::chrono::steady_clock::now();
      auto again = make();
      const auto t1 = std::chrono::steady_clock::now();
      ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
      (void)again;
    }
    std::sort(ms.begin(), ms.end());
    save(group, op, result);
    timings << group << "," << op << "," << ms[ms.size() / 2] << "\n";
    std::cout << group << " " << op << " " << ms[ms.size() / 2] << " ms\n";
  } catch (const pluss::Error& e) {
    timings << group << "," << op << ",error\n";
    std::cout << group << " " << op << " ERROR " << e.message() << "\n";
  }
}

static Columns scalar(double v) { return {{"value", {v}}}; }
static Columns vec(const Shelf& s) { return {{"value", to_vec(s)}}; }
static Columns tvec(const Shelf& s) { return {{"value", text_vec(s)}}; }
#define SOP(name, expr) run_with("series", name, [&] { return expr; }, vec)
#define FOP(name, expr) run_with("frame", name, [&] { return expr; }, frame_cols)

int main(int argc, char** argv) {
  folder = argv[1];
  const std::int64_t n = std::stoll(argv[2]);
  repeats = std::stoll(argv[3]);
  if (argc > 4) only = argv[4];
  timings.open(folder + "/pluss_timings.csv", std::ios::app);

  const auto a_vals = read_bin<double>("a.bin", n);
  const auto b_vals = read_bin<double>("b.bin", n);
  const auto k_vals = read_bin<std::int64_t>("k.bin", n);
  const auto a_null = read_bin<std::uint8_t>("a_null.bin", n);
  std::vector<bool> a_valid(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) a_valid[static_cast<std::size_t>(i)] = a_null[static_cast<std::size_t>(i)] == 0;

  const Shelf a(pluss::make_series(a_vals), pluss::make_series(a_valid));
  const Shelf b(pluss::make_series(b_vals));
  const Shelf k(pluss::make_series(k_vals));

  const DataFrame df({{"a", a}, {"b", b}, {"k", k}});
  std::vector<std::int64_t> rk(1000);
  std::vector<double> rv(1000);
  for (std::int64_t i = 0; i < 1000; ++i) { rk[static_cast<std::size_t>(i)] = i; rv[static_cast<std::size_t>(i)] = static_cast<double>(i) * 0.5; }
  const DataFrame right({{"k", Shelf(pluss::make_series(rk))}, {"v", Shelf(pluss::make_series(rv))}});
  const DataFrame ab = df.features({"a", "b"});

  if (want("core")) {
  // ---- Series
  run_with("series", "sum", [&] { return a.sum().to_dbl(); }, scalar);
  run_with("series", "mean", [&] { return a.mean().to_dbl(); }, scalar);
  run_with("series", "std", [&] { return a.std().to_dbl(); }, scalar);
  run_with("series", "var", [&] { return a.var().to_dbl(); }, scalar);
  run_with("series", "min", [&] { return a.min().to_dbl(); }, scalar);
  run_with("series", "max", [&] { return a.max().to_dbl(); }, scalar);
  run_with("series", "median", [&] { return a.median().to_dbl(); }, scalar);
  run_with("series", "nunique", [&] { return static_cast<double>(k.ndistinct().to_int()); }, scalar);
  run_with("series", "corr", [&] { return a.corr(b); }, scalar);
  run_with("series", "cumsum", [&] { return a.cumsum(); }, vec);
  run_with("series", "shift", [&] { return a.shift(1); }, vec);
  run_with("series", "diff", [&] { return a.ts().diff(); }, vec);
  run_with("series", "abs", [&] { return a.abs(); }, vec);
  run_with("series", "add", [&] { return a.add(b); }, vec);
  run_with("series", "mul_scalar", [&] { return a.mul(2.5); }, vec);
  run_with("series", "clip", [&] { return a.clip(-50.0, 50.0); }, vec);
  run_with("series", "fillna", [&] { return a.fillnull(0.0); }, vec);
  run_with("series", "dropna", [&] { return a.dropnull(); }, vec);
  run_with("series", "filter", [&] { return b.filter(b.gt(0.0)); }, vec);
  run_with("series", "sort", [&] { return a.arrange(); }, vec);
  run_with("series", "rank", [&] { return a.rank(); }, vec);
  run_with("series", "quantile", [&] { return a.percentiles({0.25, 0.5, 0.75}); }, vec);
  run_with("series", "rolling_mean", [&] { return a.ts().rolling(10); }, vec);
  run_with("series", "ewm_mean", [&] { return a.ts().ewm(0.1); }, vec);

  // ---- DataFrame
  run_with("frame", "sum", [&] { return ab.sum(); }, per_feature);
  run_with("frame", "mean", [&] { return ab.mean(); }, per_feature);
  run_with("frame", "std", [&] { return ab.std(); }, per_feature);
  run_with("frame", "corr", [&] { return ab.corr(); }, frame_cols);
  run_with("frame", "group_sum", [&] { return df.group().by({"k"}).sum(); }, frame_cols);
  run_with("frame", "group_mean", [&] { return df.group().by({"k"}).mean(); }, frame_cols);
  run_with("frame", "group_count", [&] { return df.group().by({"k"}).count(); }, frame_cols);
  run_with("frame", "sort", [&] { return df.sort().by("b").yield(); }, frame_cols);
  run_with("frame", "filter", [&] { return df.filter(df.features("b") > 0.0); }, frame_cols);
  run_with("frame", "merge", [&] { return df.unify("k", right, "k", "left"); }, frame_cols);
  run_with("frame", "dropna", [&] { return df.dropnull(); }, frame_cols);
  run_with("frame", "fillna", [&] { return df.fillnull(0.0); }, frame_cols);
  run_with("frame", "cumsum", [&] { return ab.cumsum(); }, frame_cols);
  run_with("frame", "shift", [&] { return ab.shift(1); }, frame_cols);
  run_with("frame", "rank", [&] { return ab.rank(); }, frame_cols);
  run_with("frame", "drop_duplicates", [&] { return df.drop_duplicates(std::vector<std::string_view>{"k"}); }, frame_cols);
  }
  #include "family_elementwise.inc"
  #include "family_reductions.inc"
  #include "family_text.inc"
  #include "family_calendar.inc"
  #include "family_missing.inc"
  #include "family_group.inc"
  #include "family_sort.inc"
#include "family_window.inc"
#include "family_reshape.inc"
#include "family_merge.inc"
#include "family_labels.inc"
#include "family_sql.inc"
#include "family_ts.inc"
#include "family_access.inc"
#include "family_io.inc"
  return 0;
}
