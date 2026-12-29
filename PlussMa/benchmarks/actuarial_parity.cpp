// Runs the actuarial tools on the cases of a file written by actuarial_parity.R, so the R run and this run use the same data.
//
//   actuarial_parity <cases file> <output file>
//
// Case line:   <id> <tool> <numbers...> | <vector 1> | <vector 2> | ...
// Output line: <id> <name> <values...>   (a call that raises pluss::Error prints <id> ERR and the message)
#include <pluss/ma.h>

#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace act = pluss::subsp::actuarial;
namespace lc = act::life_contingencies;
namespace lm = act::loss_models;
namespace am = act::actuarial_models;

namespace {

using Vec = std::vector<double>;

Vec numbers(const std::string& s) {
  std::istringstream in(s);
  Vec v;
  std::string t;
  while (in >> t) v.push_back(std::stod(t));
  return v;
}

pluss::Series S(const Vec& v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(pluss::ScalarType::Float64); }

struct Out {
  std::ofstream f;
  std::string id;
  void put(const char* name, const pluss::Series& s) {
    f << id << ' ' << name << std::setprecision(17);
    for (double x : s.to(pluss::pCPU, pluss::ScalarType::Float64).reshape({-1}).items<double>()) f << ' ' << x;
    f << '\n';
  }
};

struct Call {
  Vec s;                // the scalars of the case
  std::vector<Vec> v;   // the vectors of the case
  Out* out;
  void put(const char* name, const pluss::Series& x) const { out->put(name, x); }
  pluss::Series vec(std::size_t i) const { return S(v.at(i)); }
};

const std::map<std::string, std::function<void(const Call&)>>& tools() {
  static const std::map<std::string, std::function<void(const Call&)>> t = {
      {"gompertz", [](const Call& c) {  // s: b c; v0: ages
         const auto m = act::mortality::gompertz(c.vec(0), c.s[0], c.s[1]);
         c.put("qx", m.qx()); c.put("force", lc::gompertz_force(c.vec(0), c.s[0], c.s[1])); c.put("px", m.px());
         c.put("survival", m.survival()); c.put("pmf", m.lifetime_pmf()); c.put("lx", m.life_table(c.s[2]));
       }},
      {"makeham", [](const Call& c) {  // s: a b c radix; v0: ages
         const auto m = act::mortality::makeham(c.vec(0), c.s[0], c.s[1], c.s[2]);
         c.put("qx", m.qx()); c.put("force", lc::makeham_force(c.vec(0), c.s[0], c.s[1], c.s[2])); c.put("px", m.px());
         c.put("survival", m.survival()); c.put("pmf", m.lifetime_pmf()); c.put("lx", m.life_table(c.s[3]));
       }},
      {"life_table", [](const Call& c) {  // s: radix; v0: qx
         const auto q = c.vec(0);
         const auto l = lc::lx_qx(q, c.s[0]);
         c.put("lx", l); c.put("dx", lc::dx_lx(l)); c.put("px", lc::px_lx(l)); c.put("qx_back", lc::qx_lx(l));
         c.put("px_qx", lc::px_qx(q)); c.put("force", lc::force_qx(q)); c.put("hazard", lc::hazard_qx(q));
         c.put("qx_force", lc::qx_force(lc::force_qx(q))); c.put("pmf", lc::lifetime_pmf(q));
         c.put("curtate_mean", lc::curtate_mean(q)); c.put("curtate_curve", lc::curtate_curve(q));
         c.put("lx_px", lc::lx_px(lc::px_qx(q), c.s[0])); c.put("qx_px", lc::qx_px(lc::px_qx(q)));
         c.put("survival_force", lc::survival_force(lc::force_qx(q)));
       }},
      {"select", [](const Call& c) {  // s: years; v0 select, v1 ultimate
         c.put("qx", lc::select_qx(c.vec(0), c.vec(1), static_cast<std::int64_t>(c.s[0])));
         c.put("qx_model", act::mortality::select_ultimate(c.vec(0), c.vec(1), static_cast<std::int64_t>(c.s[0])).qx());
       }},
      {"epv", [](const Call& c) {  // s: interest; v0 qx
         const auto q = c.vec(0); const double i = c.s[0];
         c.put("survival", act::survival_curve(q)); c.put("annuity_due", act::annuity_due(q, i));
         c.put("annuity_immediate", act::annuity_immediate(q, i)); c.put("term", act::term_insurance(q, i));
         c.put("pure_endowment", act::pure_endowment(q, i)); c.put("endowment", act::endowment_insurance(q, i));
         c.put("premium", act::endowment_premium(q, i)); c.put("reserve", act::endowment_reserve(q, i));
       }},
      {"commutation", [](const Call& c) {  // s: interest radix; v0 qx
         const auto t = act::commutation_table(c.vec(0), c.s[0], c.s[1]);
         c.put("lx", t.lx); c.put("dx", t.dx); c.put("D", t.D); c.put("N", t.N); c.put("C", t.C); c.put("M", t.M);
       }},
      {"valuation", [](const Call& c) {  // s: interest years; v0 qx
         const auto n = static_cast<std::int64_t>(c.s[1]);
         act::Basis b{act::mortality::from_qx(c.vec(0)), act::discount::flat(c.s[0])};
         const auto val = act::operators::value(b);
         c.put("annuity_start", val(act::cashflow::annuity(n, 1000.0, act::PaymentTiming::Start)));
         c.put("annuity_end", val(act::cashflow::annuity(n, 1000.0, act::PaymentTiming::End)));
         c.put("death", val(act::cashflow::death(n, 50000.0)));
         c.put("survival", val(act::cashflow::survival(n, 50000.0)));
         c.put("endowment", val(act::cashflow::endowment(n, 50000.0, 20000.0)));
         const auto curve = act::discount::curve(c.vec(1));
         act::Basis bc{act::mortality::from_qx(c.vec(0)), curve};
         c.put("annuity_curve", act::operators::value(bc)(act::cashflow::annuity(n, 1.0)));
       }},
      {"loss_moments", [](const Call& c) {  // s: lambda r p mu sigma shape scale loc sev_mean sev_var
         const auto po = lm::poisson_moments(c.s[0]); const auto nb = lm::negbin_moments(c.s[1], c.s[2]);
         const auto ln = lm::lognormal_moments(c.s[3], c.s[4]); const auto ga = lm::gamma_moments(c.s[5], c.s[6], c.s[7]);
         c.put("poisson_mean", po.mean); c.put("poisson_var", po.variance); c.put("negbin_mean", nb.mean); c.put("negbin_var", nb.variance);
         c.put("lognormal_mean", ln.mean); c.put("lognormal_var", ln.variance); c.put("gamma_mean", ga.mean); c.put("gamma_var", ga.variance);
         const auto cp = lm::compound_poisson(c.s[0], c.s[8], c.s[9]); const auto cn = lm::compound_negbin(c.s[1], c.s[2], c.s[8], c.s[9]);
         c.put("cpois_mean", cp.mean); c.put("cpois_var", cp.variance); c.put("cnegbin_mean", cn.mean); c.put("cnegbin_var", cn.variance);
         const auto ag = lm::aggregate_moments(po.mean, po.variance, ln.mean, ln.variance);
         c.put("aggregate_mean", ag.mean); c.put("aggregate_var", ag.variance);
       }},
      {"loss_pmf", [](const Call& c) {  // s: lambda r p max
         const auto m = static_cast<std::int64_t>(c.s[3]);
         c.put("poisson", lm::poisson_pmf(c.s[0], m)); c.put("negbin", lm::negbin_pmf(c.s[1], c.s[2], m));
       }},
      {"layers", [](const Call& c) {  // s: attachment limit share; v0 losses
         const auto x = c.vec(0);
         c.put("excess", lm::excess_loss(x, c.s[0])); c.put("layer", lm::loss_layer(x, c.s[0], c.s[1]));
         c.put("layer_premium", lm::layer_premium(x, c.s[0], c.s[1])); c.put("stoploss", lm::stoploss(x, c.s[0]));
         c.put("op_deductible", act::operators::deductible(c.s[0])(x)); c.put("op_limit", act::operators::limit(c.s[1])(x));
         c.put("op_coinsurance", act::operators::coinsurance(c.s[2])(x));
         c.put("op_layer", act::operators::layer(c.s[0], c.s[1], c.s[2])(x)); c.put("op_mean", act::operators::mean()(x));
       }},
      {"lev", [](const Call& c) {  // s: mu sigma shape scale loc attachment limit cap
         c.put("lognormal_lev", lm::lognormal_lev(c.s[0], c.s[1], c.s[7]));
         c.put("lognormal_layer", lm::lognormal_layer(c.s[0], c.s[1], c.s[5], c.s[6]));
         c.put("gamma_lev", lm::gamma_lev(c.s[2], c.s[3], c.s[4], c.s[7]));
         c.put("gamma_layer", lm::gamma_layer(c.s[2], c.s[3], c.s[4], c.s[5], c.s[6]));
       }},
      {"ratemaking", [](const Call& c) {  // s: fixed var profit k; v0 losses v1 exposure v2 current v3 manual
         const auto L = c.vec(0), E = c.vec(1), P = c.vec(2), M = c.vec(3);
         c.put("claim_cost", am::claim_cost(E, c.vec(4), c.vec(5)));
         c.put("pure_premium", am::pure_premium(L, E)); c.put("loss_ratio", am::loss_ratio(L, P));
         c.put("premium_curve", am::premium_curve(L, E)); c.put("ratio_curve", am::ratio_curve(L, P));
         c.put("weight", am::credibility_weight(E, c.s[3])); c.put("blend", am::credibility_blend(am::premium_curve(L, E), M, E, c.s[3]));
         const auto ind = am::indicated_premium(am::premium_curve(L, E), c.s[0], c.s[1], c.s[2]);
         c.put("indicated", ind); c.put("rate_change", am::rate_change(P, ind));
         c.put("experience_change", am::experience_change(L, E, P, c.s[0], c.s[1], c.s[2]));
         const auto pr = act::operators::price(act::Loads{c.s[0], c.s[1], c.s[2]})(act::Experience{L, E, P});
         c.put("op_pure", pr.pure_premium); c.put("op_indicated", pr.indicated_premium); c.put("op_rate_change", pr.rate_change);
         c.put("op_credibility", act::operators::credibility(c.s[3])(act::CredibilityInput{am::premium_curve(L, E), M, E}));
       }},
      {"triangle", [](const Call& c) {  // s: rows cols; v0 triangle (zero padded) v1 expected v2 percent
         const auto rows = static_cast<std::int64_t>(c.s[0]), cols = static_cast<std::int64_t>(c.s[1]);
         const auto T = c.vec(0).reshape({rows, cols});
         const auto af = am::age_factors(T); const auto cdf = am::ladder_cdf(af);
         c.put("age_factors", af); c.put("cdf", cdf); c.put("ultimate", am::ladder_ultimate(T, cdf)); c.put("reserve", am::ladder_reserve(T, cdf));
         const auto r = act::operators::chain_ladder()(act::triangle::cumulative(T));
         c.put("op_age", r.age_to_age); c.put("op_cdf", r.cdf); c.put("op_ultimate", r.ultimate); c.put("op_reserve", r.reserve);
         const auto latest = c.vec(3);
         c.put("bf_ultimate", am::bf_ultimate(latest, c.vec(1), c.vec(2))); c.put("bf_reserve", am::bf_reserve(c.vec(1), c.vec(2)));
         const auto bf = act::operators::bornhuetter_ferguson(c.vec(1), c.vec(2))(act::triangle::cumulative(T));
         c.put("op_bf_ultimate", bf.ultimate); c.put("op_bf_reserve", bf.reserve);
       }},
  };
  return t;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 3) { std::cerr << "usage: actuarial_parity <cases> <output>\n"; return 2; }
  std::ifstream in(argv[1]);
  Out out{std::ofstream(argv[2]), ""};
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::vector<std::string> parts;
    std::size_t a = 0, b;
    while ((b = line.find('|', a)) != std::string::npos) { parts.push_back(line.substr(a, b - a)); a = b + 1; }
    parts.push_back(line.substr(a));
    std::istringstream head(parts[0]);
    std::string tool, rest, t;
    head >> out.id >> tool;
    while (head >> t) rest += t + " ";
    try {
      Call c{numbers(rest), {}, &out};
      for (std::size_t i = 1; i < parts.size(); ++i) c.v.push_back(numbers(parts[i]));
      tools().at(tool)(c);
    } catch (const pluss::Error& e) {
      out.f << out.id << " ERR " << e.message() << '\n';
    }
  }
  return 0;
}
