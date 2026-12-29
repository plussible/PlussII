// Runs the hypothesis tests of pluss::subsp::stats::inference::hypothesis on the cases of a file written by
// stats_tests_parity.R, so the R run and this run use the same data.
//
//   stats_tests_parity <cases file> <output file>
//
// Case line:   <id> <test> <numbers...> | <first data> | <second data>
// Output line: <id> <name> <value>   (one per reported value; a test that raises pluss::Error prints <id> ERR)
#include <pluss/ma.h>

#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace hyp = pluss::subsp::stats::inference::hypothesis;

namespace {

std::vector<double> numbers(const std::string& s) {
  std::istringstream in(s);
  std::vector<double> v;
  std::string t;
  while (in >> t) v.push_back(std::stod(t));
  return v;
}

pluss::Series series(const std::vector<double>& v) {
  return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64);
}

pluss::Series matrix(const std::vector<double>& v, std::int64_t rows) {
  return pluss::make_series(v, {rows, static_cast<std::int64_t>(v.size()) / rows}).to(pluss::ScalarType::Float64);
}

std::vector<double> host(const pluss::Series& s) {
  return s.to(pluss::pCPU, pluss::ScalarType::Float64).contiguous().host<double>().array().data;
}

hyp::Tail tail_of(double code) { return code == 1 ? hyp::Tail::Left : (code == 2 ? hyp::Tail::Right : hyp::Tail::Both); }

struct Out {
  std::ofstream f;
  std::string id;
  void put(const char* name, double v) { f << id << ' ' << name << ' ' << std::setprecision(17) << v << '\n'; }
  void ci(const pluss::Series& s) {
    const auto v = host(s);
    if (v.size() == 2) { put("ci_lo", v[0]); put("ci_hi", v[1]); }
  }
};

void decision(Out& o, const hyp::TestDecision& d) { o.put("stat", d.stat); o.put("p", d.pvalue); }

void run(Out& o, const std::string& test, const std::vector<double>& a, const std::vector<double>& x, const std::vector<double>& y) {
  hyp::TestOptions opt;
  if (test == "ttest") {
    opt.tail = tail_of(a[1]);
    const auto r = hyp::ttest(series(x), a[0], opt);
    decision(o, r); o.put("dof", r.dof); o.put("std_err", r.std_err); o.ci(r.ci);
  } else if (test == "ttest_paired") {
    opt.tail = tail_of(a[0]);
    const auto r = hyp::ttest_paired(series(x), series(y), opt);
    decision(o, r); o.put("dof", r.dof); o.put("std_err", r.std_err); o.ci(r.ci);
  } else if (test == "ttest2") {
    hyp::TTest2Options t2;
    t2.tail = tail_of(a[0]);
    t2.equal_variance = a[1] != 0;
    const auto r = hyp::ttest2(series(x), series(y), t2);
    decision(o, r); o.put("dof", r.dof); o.put("std_err", r.std_err); o.ci(r.ci);
  } else if (test == "ztest") {
    opt.tail = tail_of(a[2]);
    const auto r = hyp::ztest(series(x), a[0], a[1], opt);
    decision(o, r); o.put("std_err", r.std_err); o.ci(r.ci);
  } else if (test == "vartest") {
    opt.tail = tail_of(a[1]);
    const auto r = hyp::vartest(series(x), a[0], opt);
    decision(o, r); o.put("dof", r.dof); o.ci(r.ci);
  } else if (test == "vartest2" || test == "f_ratio") {
    opt.tail = tail_of(a[0]);
    const auto r = test == "vartest2" ? hyp::vartest2(series(x), series(y), opt) : hyp::f_ratio(series(x), series(y), opt);
    decision(o, r); o.put("dof1", r.dof1); o.put("dof2", r.dof2); o.ci(r.ci);
  } else if (test == "ranksum") {
    opt.tail = tail_of(a[0]);
    opt.method = a[1] == 1 ? hyp::PValueMethod::Exact : hyp::PValueMethod::Approximate;
    const auto r = hyp::ranksum(series(x), series(y), opt);
    decision(o, r); o.put("rank_sum", r.rank_sum_x); o.put("u", r.u_stat);
  } else if (test == "signrank" || test == "signrank_paired") {
    opt.tail = tail_of(a[0]);
    opt.method = a[1] == 1 ? hyp::PValueMethod::Exact : hyp::PValueMethod::Approximate;
    const auto r = test == "signrank" ? hyp::signrank(series(x), a[2], opt) : hyp::signrank(series(x), series(y), opt);
    decision(o, r); o.put("wplus", r.wplus); o.put("wminus", r.wminus);
  } else if (test == "signtest") {
    opt.tail = tail_of(a[0]);
    const auto r = hyp::signtest(series(x), a[1], opt);
    decision(o, r); o.put("positives", static_cast<double>(r.positives)); o.put("negatives", static_cast<double>(r.negatives));
  } else if (test == "kstest") {
    opt.tail = tail_of(a[2]);
    opt.method = a[3] == 1 ? hyp::PValueMethod::Exact : hyp::PValueMethod::Approximate;
    const auto r = hyp::kstest(series(x), a[0], a[1], opt);
    decision(o, r); o.put("d_plus", r.d_plus); o.put("d_minus", r.d_minus);
  } else if (test == "kstest2") {
    opt.tail = tail_of(a[0]);
    opt.method = a[1] == 1 ? hyp::PValueMethod::Exact : hyp::PValueMethod::Approximate;
    const auto r = hyp::kstest2(series(x), series(y), opt);
    decision(o, r); o.put("d_plus", r.d_plus); o.put("d_minus", r.d_minus);
  } else if (test == "jbtest") {
    const auto r = hyp::jbtest(series(x));
    decision(o, r); o.put("skewness", r.skewness); o.put("kurtosis", r.kurtosis);
  } else if (test == "normaltest") {
    const auto r = hyp::normaltest(series(x));
    decision(o, r); o.put("skewness", r.skewness); o.put("kurtosis", r.kurtosis);
    o.put("jb", r.jarque_bera); o.put("jb_p", r.jarque_bera_pvalue);
  } else if (test == "anova_1w") {
    const auto r = hyp::anova_1w(series(x), series(y));
    decision(o, r); o.put("dof_between", r.dof_between); o.put("dof_within", r.dof_within);
    o.put("ss_between", r.ss_between); o.put("ss_within", r.ss_within);
  } else if (test == "chisq_gof") {
    hyp::ChiGofOptions g;
    g.ddof = a[0];
    const auto r = y.empty() ? hyp::chisq_gof(series(x), pluss::series::undefined(), g) : hyp::chisq_gof(series(x), series(y), g);
    decision(o, r); o.put("dof", r.dof);
  } else if (test == "chisq_indep") {
    const auto r = hyp::chisq_indep(matrix(x, static_cast<std::int64_t>(a[0])));
    decision(o, r); o.put("dof", r.dof);
  } else if (test == "binomtest") {
    hyp::BinomTestOptions b;
    b.null_proportion = a[2];
    b.tail = tail_of(a[3]);
    const auto r = hyp::binomtest(a[0], a[1], b);
    o.put("p", r.pvalue); o.put("estimate", r.estimate); o.put("lower", r.lower); o.put("upper", r.upper);
  } else if (test == "fisher_exact") {
    hyp::FisherOptions f;
    f.tail = tail_of(a[4]);
    const auto r = hyp::fisher_exact(a[0], a[1], a[2], a[3], f);
    o.put("p", r.pvalue); o.put("odds_ratio", r.odds_ratio);
  } else if (test == "symmetry_test") {
    hyp::SymmetryOptions s;
    s.correction = a[1] != 0;
    const auto r = hyp::symmetry_test(matrix(x, static_cast<std::int64_t>(a[0])), s);
    decision(o, r); o.put("dof", r.dof);
  } else if (test == "cohen_kappa") {
    hyp::KappaOptions k;
    k.weights = a[1] == 1 ? hyp::KappaOptions::Weights::Linear : (a[1] == 2 ? hyp::KappaOptions::Weights::Quadratic : hyp::KappaOptions::Weights::None);
    const auto r = hyp::cohen_kappa(matrix(x, static_cast<std::int64_t>(a[0])), k);
    o.put("kappa", r.kappa); o.put("std_error", r.std_error); o.put("null_std_error", r.null_std_error);
    o.put("z", r.z); o.put("p", r.pvalue); o.put("lower", r.lower); o.put("upper", r.upper);
  } else {
    PLUSS_FAIL("unknown test " + test);
  }
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::cerr << "usage: stats_tests_parity <cases> <output>\n"; return 2; }
  std::ifstream in(argv[1]);
  Out out{std::ofstream(argv[2]), ""};
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) { if (c == '|') { parts.push_back(cur); cur.clear(); } else cur += c; }
    parts.push_back(cur);
    std::istringstream head(parts[0]);
    std::string test;
    head >> out.id >> test;
    std::string rest, t;
    while (head >> t) rest += t + " ";
    const auto a = numbers(rest);
    const auto x = parts.size() > 1 ? numbers(parts[1]) : std::vector<double>{};
    const auto y = parts.size() > 2 ? numbers(parts[2]) : std::vector<double>{};
    try {
      run(out, test, a, x, y);
    } catch (const pluss::Error& e) {
      out.f << out.id << " ERR " << e.message() << '\n';
    }
  }
  return 0;
}
