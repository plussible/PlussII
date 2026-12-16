// Differential executor for pluss::Series. series_diff.py writes cases (inputs generated once in numpy and passed to torch and
// to Series alike); this program runs each case through the public Series API and writes the outputs back for comparison.
//
//   series_diff <cases file> <results file>
//
// Case line:    C <id> <op> <nin> {<dtype> <ndim> <dims...> <view> <nvals> <vals...>}*nin <nparams> {<key> <value>}*nparams
// Result lines: R <id> OK <nout>, then per output <dtype> <ndim> <dims...> <nvals> <vals...>; or R <id> ERR <message>.
// Values are decimal text (nan, inf, -inf allowed); complex values are re im pairs; bool is 0 or 1.
// Views applied to an input after it is built: none, t (transpose of the last two axes), step2 (every second element of the last
// axis), neg (reversed through flip is not a view; skipped), so that non-contiguous operands reach the operation.
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using pluss::ScalarType;
using pluss::Series;
using Params = std::map<std::string, std::string>;
using Ins = std::vector<Series>;
using Outs = std::vector<Series>;
using Fn = std::function<Outs(const Ins &, const Params &)>;

namespace {

std::int64_t pi(const Params &p, const char *k, std::int64_t d) { auto it = p.find(k); return it == p.end() ? d : std::stoll(it->second); }
double pd(const Params &p, const char *k, double d) { auto it = p.find(k); return it == p.end() ? d : std::stod(it->second); }
bool pb(const Params &p, const char *k, bool d) { auto it = p.find(k); return it == p.end() ? d : it->second != "0"; }
bool has(const Params &p, const char *k) { return p.count(k) != 0; }
std::string ps(const Params &p, const char *k, const std::string &d = "") { auto it = p.find(k); return it == p.end() ? d : it->second; }

ScalarType st_of(const std::string &n) {
  static const std::map<std::string, ScalarType> m = {
      {"float32", ScalarType::Float32}, {"float64", ScalarType::Float64}, {"int64", ScalarType::Int64}, {"int32", ScalarType::Int32},
      {"int16", ScalarType::Int16}, {"int8", ScalarType::Int8}, {"uint8", ScalarType::UInt8}, {"bool", ScalarType::Bool},
      {"complex64", ScalarType::Complex64}, {"complex128", ScalarType::Complex128}};
  auto it = m.find(n);
  if (it == m.end()) throw std::runtime_error("unknown dtype " + n);
  return it->second;
}

double tok(const std::string &t) {
  if (t == "nan") return std::nan("");
  if (t == "inf") return INFINITY;
  if (t == "-inf") return -INFINITY;
  return std::stod(t);
}

template <class T> void put(Series &s, const std::vector<double> &v) {
  T *p = reinterpret_cast<T *>(s.raw_data());
  for (std::size_t i = 0; i < v.size(); ++i) p[i] = static_cast<T>(v[i]);
}

Series build(const std::string &dt, const std::vector<std::int64_t> &dims, const std::vector<double> &v, const std::vector<long long> &iv) {
  const ScalarType st = st_of(dt);
  Series s = pluss::series::empty(dims, st).contiguous();
  switch (st) {
  case ScalarType::Float32: put<float>(s, v); break;
  case ScalarType::Float64: put<double>(s, v); break;
  case ScalarType::Bool: put<bool>(s, v); break;
  case ScalarType::Int8: put<std::int8_t>(s, v); break;
  case ScalarType::UInt8: put<std::uint8_t>(s, v); break;
  case ScalarType::Int16: put<std::int16_t>(s, v); break;
  case ScalarType::Int32: { auto *p = reinterpret_cast<std::int32_t *>(s.raw_data()); for (std::size_t i = 0; i < iv.size(); ++i) p[i] = static_cast<std::int32_t>(iv[i]); break; }
  case ScalarType::Int64: { auto *p = reinterpret_cast<std::int64_t *>(s.raw_data()); for (std::size_t i = 0; i < iv.size(); ++i) p[i] = iv[i]; break; }
  case ScalarType::Complex64: { auto *p = reinterpret_cast<float *>(s.raw_data()); for (std::size_t i = 0; i < v.size(); ++i) p[i] = static_cast<float>(v[i]); break; }
  case ScalarType::Complex128: { auto *p = reinterpret_cast<double *>(s.raw_data()); for (std::size_t i = 0; i < v.size(); ++i) p[i] = v[i]; break; }
  default: throw std::runtime_error("unsupported input dtype");
  }
  return s;
}

Series apply_view(const Series &s, const std::string &view) {
  if (view == "none") return s;
  if (view == "t") return s.transpose(-2, -1);
  if (view == "step2") return s.slice(-1, 0, s.size(-1), 2);
  throw std::runtime_error("unknown view " + view);
}

void emit(std::ostream &o, const Series &out) {
  Series c = out.contiguous();
  const std::string dt(c.dtype().name);
  const std::int64_t n = c.numel();
  o << dt << ' ' << c.dim();
  for (std::int64_t i = 0; i < c.dim(); ++i) o << ' ' << c.size(i);
  const bool cplx = dt == "complex64" || dt == "complex128";
  o << ' ' << (cplx ? 2 * n : n);
  char buf[64];
  auto f = [&](double x) { std::snprintf(buf, sizeof buf, std::isnan(x) ? "nan" : std::isinf(x) ? (x > 0 ? "inf" : "-inf") : "%.17g", x); o << ' ' << buf; };
  const ScalarType st = c.dtype().scalar;
  const void *raw = c.raw_data();
  for (std::int64_t i = 0; i < (cplx ? 2 * n : n); ++i) {
    switch (st) {
    case ScalarType::Float32: case ScalarType::Complex64: f(static_cast<const float *>(raw)[i]); break;
    case ScalarType::Float64: case ScalarType::Complex128: f(static_cast<const double *>(raw)[i]); break;
    case ScalarType::Bool: o << ' ' << (static_cast<const bool *>(raw)[i] ? 1 : 0); break;
    case ScalarType::Int8: o << ' ' << (int)static_cast<const std::int8_t *>(raw)[i]; break;
    case ScalarType::UInt8: o << ' ' << (int)static_cast<const std::uint8_t *>(raw)[i]; break;
    case ScalarType::Int16: o << ' ' << static_cast<const std::int16_t *>(raw)[i]; break;
    case ScalarType::Int32: o << ' ' << static_cast<const std::int32_t *>(raw)[i]; break;
    case ScalarType::Int64: o << ' ' << static_cast<const std::int64_t *>(raw)[i]; break;
    default: throw std::runtime_error("unsupported output dtype " + dt);
    }
  }
  o << '\n';
}

std::map<std::string, Fn> &registry() { static std::map<std::string, Fn> r; return r; }
struct Reg { Reg(const char *n, Fn f) { registry()[n] = std::move(f); } };
#define OP(name, ...) static Reg reg_##name(#name, __VA_ARGS__)
#define UNARY(name) static Reg reg_u_##name(#name, [](const Ins &i, const Params &) -> Outs { return {i[0].name()}; })
#define BINARY(name) static Reg reg_b_##name(#name, [](const Ins &i, const Params &) -> Outs { return {i[0].name(i[1])}; })
#define BINARY_S(name) static Reg reg_bs_##name(#name "_s", [](const Ins &i, const Params &p) -> Outs { return {i[0].name(pd(p, "s", 0))}; })

#include "series_diff_ops.inc"

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) { std::fprintf(stderr, "usage: series_diff <cases> <results>\n"); return 2; }
  std::ifstream in(argv[1]);
  std::ofstream out(argv[2]);
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream ls(line);
    std::string c, id, op;
    ls >> c >> id >> op;
    try {
      int nin = 0; ls >> nin;
      Ins ins;
      for (int k = 0; k < nin; ++k) {
        std::string dt, view; int nd; ls >> dt >> nd;
        std::vector<std::int64_t> dims(nd);
        for (auto &d : dims) ls >> d;
        std::size_t nv; ls >> view >> nv;
        std::vector<double> v; std::vector<long long> iv;
        const bool integral = dt.rfind("int", 0) == 0 || dt.rfind("uint", 0) == 0;
        for (std::size_t j = 0; j < nv; ++j) {
          std::string t; ls >> t;
          if (integral) { iv.push_back(std::stoll(t)); v.push_back(static_cast<double>(iv.back())); } else v.push_back(tok(t));
        }
        ins.push_back(apply_view(build(dt, dims, v, iv), view));
      }
      int np = 0; ls >> np;
      Params p;
      for (int k = 0; k < np; ++k) { std::string key, val; ls >> key >> val; p[key] = val; }
      auto it = registry().find(op);
      if (it == registry().end()) { out << "R " << id << " ERR unregistered\n"; continue; }
      Outs res = it->second(ins, p);
      std::ostringstream body;
      for (auto &r : res) emit(body, r);
      out << "R " << id << " OK " << res.size() << "\n" << body.str();
    } catch (const std::exception &e) {
      std::string m = e.what();
      for (auto &ch : m) if (ch == '\n' || ch == '\r') ch = ' ';
      out << "R " << id << " ERR " << m.substr(0, 300) << "\n";
    }
  }
  return 0;
}
