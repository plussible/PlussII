#pragma once

// Polymer physics and polymerization kinetics, batched over lanes (every function treats leading axes as independent lanes).
//
//  * Chain statistics. Freely-jointed chain <R^2> = N b^2; freely-rotating chain (Flory, Statistical Mechanics of Chain Molecules, 1969,
//    eq. for <R^2> with fixed bond angle): <R^2> = N b^2 (1+c)/(1-c) - 2 b^2 c (1-c^N)/(1-c)^2, c = cos(theta);
//    worm-like chain (Kratky & Porod, Rec. Trav. Chim. 68 (1949) 1106): <R^2> = 2 P L [1 - (P/L)(1 - e^{-L/P})] and
//    (Benoit & Doty, J. Phys. Chem. 57 (1953) 958): <Rg^2> = P L/3 - P^2 + 2 P^3/L - 2 (P^4/L^2)(1 - e^{-L/P});
//    force-extension: freely-jointed chain x/L = coth(a) - 1/a, a = f b / kT (Kuhn & Grun 1942); worm-like chain
//    Marko & Siggia, Macromolecules 28 (1995) 8759: f P/kT = z + 1/(4 (1-z)^2) - 1/4, z = x/L (inverted by bisection).
//  * Molecular-weight distributions. Flory (1936) most probable distribution n_x = (1-p) p^{x-1}, w_x = x (1-p)^2 p^{x-1} with
//    Carothers' X_n = (1+r)/(1+r-2rp); Poisson distribution of living polymerization n_x = e^{-nu} nu^{x-1}/(x-1)!
//    (Flory 1940); averages Mn, Mw, Mz and dispersity from any discrete distribution.
//  * Free-radical polymerization by the method of moments (Odian, Principles of Polymerization, 4th ed., ch. 3; Kiparissides,
//    Chem. Eng. Sci. 51 (1996) 1637): initiator decomposition, propagation, termination by combination and disproportionation and
//    transfer to monomer; state y = [I, M, lambda_0..2 (live chains), mu_0..2 (dead chains)] with exact closed moment equations,
//    plus the quasi-steady-state results.
//  * Copolymerization: Mayo & Lewis, J. Am. Chem. Soc. 66 (1944) 1594 composition equation, azeotrope, and the composition drift with
//    conversion (Skeist 1946 ODE and its closed form, Meyer & Lowry, J. Polym. Sci. A 3 (1965) 2843).
//  * Flory-Huggins solutions (Flory 1942, Huggins 1941): free energy of mixing, chemical potentials, spinodal, critical point and the
//    binodal (coexistence) by a batched Newton solve on the two equal-chemical-potential conditions.
// Lengths in consistent units; energies in units of kT where a function says so.

#include "pluss/subsp/math/roots.h"
#include "pluss/subsp/natsci/common/dynamics.h"
#include "pluss/tils/kit/parallel.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace pluss::subsp::natsci::chemistry::polymers {

namespace dynamics = ::pluss::subsp::natsci::common::dynamics;
namespace roots = ::pluss::subsp::math::roots;
using dynamics::Coeff;

// ---- chain statistics ---------------------------------------------------------------------------------
inline Series fjc_mean_square_end_to_end(const Series &n_bonds, const Coeff &bond_length) {
  return n_bonds.mul(bond_length.on(n_bonds).square());
}

inline Series freely_rotating_mean_square_end_to_end(const Series &n_bonds, const Coeff &bond_length, const Coeff &cos_theta) {
  const Series b2 = bond_length.on(n_bonds).square();
  const Series c = cos_theta.on(n_bonds);
  const Series one_minus = c.mul(-1.0).add(1.0);
  const Series cn = c.pow(n_bonds);
  return n_bonds.mul(b2).mul(c.add(1.0)).div(one_minus).sub(b2.mul(c).mul(2.0).mul(cn.mul(-1.0).add(1.0)).div(one_minus.square()));
}

inline Series wlc_mean_square_end_to_end(const Series &contour_length, const Coeff &persistence_length) {
  const Series big_l = contour_length;
  const Series p = persistence_length.on(big_l);
  const Series x = big_l.div(p);
  // 2 P L (1 - (1 - e^-x)/x); for small x the difference cancels: L^2 (1 - x/3 + x^2/12 - x^3/60 + ...)
  const Series term = x.mul(-1.0).expm1().mul(-1.0).div(x); // (1 - e^-x)/x
  const Series exact = p.mul(big_l).mul(2.0).mul(term.mul(-1.0).add(1.0));
  const Series series = big_l.square().mul(x.mul(-1.0 / 3.0).add(1.0).add(x.square().mul(1.0 / 12.0)).sub(x.pow(3.0).mul(1.0 / 60.0)));
  return pluss::series::where(x.lt(1e-3), series, exact);
}

inline Series wlc_radius_of_gyration_squared(const Series &contour_length, const Coeff &persistence_length) {
  const Series big_l = contour_length;
  const Series p = persistence_length.on(big_l);
  const Series x = big_l.div(p);
  // Rg^2 / L^2 = 1/(3x) - 1/x^2 + 2/x^3 - (2/x^4)(1 - e^-x)
  const Series inv = x.reciprocal();
  const Series direct = inv.mul(1.0 / 3.0).sub(inv.square()).add(inv.pow(3.0).mul(2.0)).sub(inv.pow(4.0).mul(2.0).mul(x.mul(-1.0).expm1().mul(-1.0)));
  // small x: 1/12 + 2 sum_{m>=5} (-1)^m x^{m-4}/m!
  Series series = x.mul(0.0).add(1.0 / 12.0);
  double fact = 120.0; // 5!
  for (int m = 5; m <= 14; ++m) {
    series = series.add(x.pow(static_cast<double>(m - 4)).mul(2.0 * ((m % 2) ? -1.0 : 1.0) / fact));
    fact *= static_cast<double>(m + 1);
  }
  return pluss::series::where(x.lt(0.2), series, direct).mul(big_l.square());
}

// fractional extension x/L of a freely-jointed chain under force f: Langevin function of a = f b / kT
inline Series fjc_extension(const Series &force, const Coeff &kuhn_length, const Coeff &kt) {
  const Series a = force.mul(kuhn_length.on(force)).div(kt.on(force));
  const Series aa = a.abs();
  const Series sinh_a = aa.clamp(1e-12, 300.0).sinh();
  const Series cosh_a = aa.clamp(1e-12, 300.0).cosh();
  const Series large = cosh_a.div(sinh_a).sub(aa.clamp(1e-12, 300.0).reciprocal());
  const Series small = aa.mul(1.0 / 3.0).sub(aa.pow(3.0).mul(1.0 / 45.0)).add(aa.pow(5.0).mul(2.0 / 945.0)).sub(aa.pow(7.0).mul(1.0 / 4725.0));
  const Series magnitude = pluss::series::where(aa.lt(0.05), small, large);
  return pluss::series::where(a.lt(0.0), magnitude.mul(-1.0), magnitude);
}

// Marko-Siggia interpolation: force at fractional extension z in [0, 1)
inline Series wlc_force(const Series &z, const Coeff &persistence_length, const Coeff &kt) {
  const Series one_minus = z.mul(-1.0).add(1.0);
  return z.add(one_minus.square().mul(4.0).reciprocal()).sub(0.25).mul(kt.on(z)).div(persistence_length.on(z));
}

// fractional extension at force f (>= 0): root of wlc_force(z) = f on [0, 1) by bisection (monotone), all lanes together
inline Series wlc_extension(const Series &force, const Coeff &persistence_length, const Coeff &kt) {
  const Series lo = force.mul(0.0);
  const Series hi = force.mul(0.0).add(1.0 - 1e-14);
  const auto residual = [&](const Series &z) { return wlc_force(z, persistence_length, kt).sub(force); };
  roots::Options opt;
  opt.max_iterations = 80;
  return roots::bisect(residual, lo, hi, opt).root;
}

// ---- molecular-weight distributions --------------------------------------------------------------------
// x: degrees of polymerization [..., X] (broadcast against p [..., 1] or scalar)
inline Series flory_number_fraction(const Series &x, const Coeff &p) {
  const Series pp = p.on(x);
  return pp.mul(-1.0).add(1.0).mul(pp.pow(x.sub(1.0)));
}
inline Series flory_weight_fraction(const Series &x, const Coeff &p) {
  const Series pp = p.on(x);
  return x.mul(pp.mul(-1.0).add(1.0).square()).mul(pp.pow(x.sub(1.0)));
}
// Carothers equation with stoichiometric ratio r <= 1: X_n = (1 + r)/(1 + r - 2 r p)
inline Series carothers_degree_of_polymerization(const Series &conversion, const Coeff &r = 1.0) {
  const Series rr = r.on(conversion);
  if (conversion.amin().item<double>() < 0.0 || conversion.amax().item<double>() > 1.0)
    PLUSS_FAIL("natsci::polymers::carothers_degree_of_polymerization: the conversion must be a fraction between 0 and 1 (95 percent is 0.95)");
  const Series denominator = rr.add(1.0).sub(rr.mul(conversion).mul(2.0));
  if (denominator.amin().item<double>() <= 0.0)
    PLUSS_FAIL("natsci::polymers::carothers_degree_of_polymerization: the degree of polymerization is unbounded at this conversion (1 + r - 2 r p must stay positive)");
  return rr.add(1.0).div(denominator);
}
// Poisson distribution of a living polymerization with nu monomer units added per initiator (x = 1, 2, ...)
inline Series poisson_number_fraction(const Series &x, const Coeff &nu) {
  const Series v = nu.on(x);
  return v.mul(-1.0).add(x.sub(1.0).mul(v.log())).sub(x.lgamma()).exp();
}

struct MolecularWeights final {
  Series mn = pluss::series::undefined();
  Series mw = pluss::series::undefined();
  Series mz = pluss::series::undefined();
  Series dispersity = pluss::series::undefined();
};
// averages of a discrete number distribution n [..., X] over degrees x [..., X] (or [X]); repeat-unit mass m0
inline MolecularWeights molecular_weights(const Series &x, const Series &n, const Coeff &m0 = 1.0) {
  const Series s0 = n.sum(-1, false);
  const Series s1 = x.mul(n).sum(-1, false);
  const Series s2 = x.square().mul(n).sum(-1, false);
  const Series s3 = x.pow(3.0).mul(n).sum(-1, false);
  MolecularWeights out;
  const Series mass = m0.on(s0);
  out.mn = s1.div(s0).mul(mass);
  out.mw = s2.div(s1).mul(mass);
  out.mz = s3.div(s2).mul(mass);
  out.dispersity = out.mw.div(out.mn);
  return out;
}

// ---- free-radical polymerization (method of moments) ----------------------------------------------------
struct RadicalKinetics final {
  Coeff kd = 0.0;   // initiator decomposition, 1/s
  Coeff f = 0.5;    // initiator efficiency
  Coeff kp = 0.0;   // propagation
  Coeff ktc = 0.0;  // termination by combination (radical-loss rate coefficient: loss rate = ktc lambda_0^2)
  Coeff ktd = 0.0;  // termination by disproportionation
  Coeff ktm = 0.0;  // transfer to monomer
};

// y [..., 8] = [I, M, lam0, lam1, lam2, mu0, mu1, mu2]; lam_k = sum n^k [P_n.], mu_k = sum n^k [D_n]
inline dynamics::RateFn free_radical_rates(const RadicalKinetics &k) {
  return [k](const Series &y) {
    const Series i = y.select(-1, 0), m = y.select(-1, 1), l0 = y.select(-1, 2), l1 = y.select(-1, 3), l2 = y.select(-1, 4);
    const Series kd = k.kd.on(i), f = k.f.on(i), kp = k.kp.on(i), ktc = k.ktc.on(i), ktd = k.ktd.on(i), ktm = k.ktm.on(i);
    const Series kt = ktc.add(ktd);
    const Series ri = kd.mul(f).mul(i).mul(2.0); // radicals formed per time; each starts a chain of length 1
    const Series pm = kp.mul(m), tm = ktm.mul(m);
    const Series di = kd.mul(i).mul(-1.0);
    const Series dm = pm.add(tm).mul(l0).add(ri).mul(-1.0);
    const Series dl0 = ri.sub(kt.mul(l0).mul(l0));
    const Series dl1 = ri.add(pm.mul(l0)).add(tm.mul(l0.sub(l1))).sub(kt.mul(l0).mul(l1));
    const Series dl2 = ri.add(pm.mul(l1.mul(2.0).add(l0))).add(tm.mul(l0.sub(l2))).sub(kt.mul(l0).mul(l2));
    const Series dm0 = tm.mul(l0).add(ktd.mul(l0).mul(l0)).add(ktc.mul(l0).mul(l0).mul(0.5));
    const Series dm1 = tm.mul(l1).add(kt.mul(l0).mul(l1));
    const Series dm2 = tm.mul(l2).add(ktd.mul(l0).mul(l2)).add(ktc.mul(l0.mul(l2).add(l1.square())));
    const std::vector<Series> tail{dm.unsqueeze(-1), dl0.unsqueeze(-1), dl1.unsqueeze(-1), dl2.unsqueeze(-1), dm0.unsqueeze(-1), dm1.unsqueeze(-1), dm2.unsqueeze(-1)};
    return di.unsqueeze(-1).unite(tail, -1);
  };
}

// number- and weight-average molar mass of the polymer made so far (live + dead chains), repeat-unit mass m0
inline MolecularWeights radical_molecular_weights(const Series &y, const Coeff &m0 = 1.0) {
  const Series n0 = y.select(-1, 2).add(y.select(-1, 5));
  const Series n1 = y.select(-1, 3).add(y.select(-1, 6));
  const Series n2 = y.select(-1, 4).add(y.select(-1, 7));
  MolecularWeights out;
  const Series mass = m0.on(n0);
  out.mn = n1.div(n0).mul(mass);
  out.mw = n2.div(n1).mul(mass);
  out.mz = out.mw; // third moment is not tracked by this closure
  out.dispersity = out.mw.div(out.mn);
  return out;
}

// quasi-steady-state radical concentration  lam0 = sqrt(R_i / k_t),  R_i = 2 f kd [I]
inline Series qssa_radical_concentration(const Series &initiator, const RadicalKinetics &k) {
  const Series ri = k.kd.on(initiator).mul(k.f.on(initiator)).mul(initiator).mul(2.0);
  return ri.div(k.ktc.on(initiator).add(k.ktd.on(initiator))).sqrt();
}
// instantaneous polymerization rate  R_p = kp [M] lam0
inline Series qssa_polymerization_rate(const Series &monomer, const Series &initiator, const RadicalKinetics &k) {
  return k.kp.on(monomer).mul(monomer).mul(qssa_radical_concentration(initiator, k));
}
// instantaneous kinetic chain length  nu = kp [M] lam0 / R_i  (propagations per radical formed)
inline Series qssa_kinetic_chain_length(const Series &monomer, const Series &initiator, const RadicalKinetics &k) {
  const Series ri = k.kd.on(initiator).mul(k.f.on(initiator)).mul(initiator).mul(2.0);
  return qssa_polymerization_rate(monomer, initiator, k).div(ri);
}

// ---- copolymerization --------------------------------------------------------------------------------
// instantaneous copolymer composition F1 from the monomer feed fraction f1 (Mayo-Lewis)
inline Series mayo_lewis(const Series &f1, const Coeff &r1, const Coeff &r2) {
  const Series rr1 = r1.on(f1), rr2 = r2.on(f1);
  const Series f2 = f1.mul(-1.0).add(1.0);
  const Series num = rr1.mul(f1.square()).add(f1.mul(f2));
  return num.div(num.add(f1.mul(f2)).add(rr2.mul(f2.square())));
}
// azeotropic feed (F1 = f1), meaningful when both r < 1 or both r > 1
inline Series azeotrope(const Coeff &r1, const Coeff &r2, const Series &like) {
  return r2.on(like).mul(-1.0).add(1.0).div(r1.on(like).mul(-1.0).add(2.0).sub(r2.on(like)));
}
// Skeist drift: feed fraction f1 versus conversion X (batched RK4 over conversion), starting from f10
inline Series skeist_feed_fraction(const Series &f10, const Coeff &r1, const Coeff &r2, double conversion, std::int64_t steps = 400) {
  const dynamics::RateFn rate = [&](const Series &y) {
    // y = [f1, X]; d f1/dX = (f1 - F1)/(1 - X); X is carried as a state so the autonomous RK4 helper can be reused
    const Series f1 = y.select(-1, 0), x = y.select(-1, 1);
    const Series d = f1.sub(mayo_lewis(f1, r1, r2)).div(x.mul(-1.0).add(1.0));
    return d.unsqueeze(-1).unite(std::vector<Series>{d.mul(0.0).add(1.0).unsqueeze(-1)}, -1);
  };
  const Series y0 = f10.unsqueeze(-1).unite(std::vector<Series>{f10.mul(0.0).unsqueeze(-1)}, -1);
  return dynamics::simulate(rate, y0, 0.0, conversion, steps).select(-1, 0);
}
// Meyer-Lowry closed form: conversion at which the feed has drifted from f10 to f1 (r1, r2 != 1, r1 r2 < 1 branch-free formula)
inline Series meyer_lowry_conversion(const Series &f1, const Series &f10, const Coeff &r1, const Coeff &r2) {
  const Series rr1 = r1.on(f1), rr2 = r2.on(f1);
  const Series one = f1.mul(0.0).add(1.0);
  const Series alpha = rr2.div(one.sub(rr2)), beta = rr1.div(one.sub(rr1));
  const Series gamma = one.sub(rr1.mul(rr2)).div(one.sub(rr1).mul(one.sub(rr2)));
  const Series delta = one.sub(rr2).div(one.mul(2.0).sub(rr1).sub(rr2));
  const Series f2 = one.sub(f1), f20 = one.sub(f10);
  const Series ratio = f1.div(f10).pow(alpha).mul(f2.div(f20).pow(beta)).mul(f10.sub(delta).div(f1.sub(delta)).pow(gamma));
  return one.sub(ratio);
}

// ---- Flory-Huggins solutions --------------------------------------------------------------------------
// phi: volume fraction of component 2 (chain length n2); component 1 has length n1. Free energy per lattice site in kT.
inline Series fh_free_energy(const Series &phi, const Coeff &n1, const Coeff &n2, const Coeff &chi) {
  const Series one_minus = phi.mul(-1.0).add(1.0);
  return one_minus.mul(one_minus.log()).div(n1.on(phi)).add(phi.mul(phi.log()).div(n2.on(phi))).add(chi.on(phi).mul(phi).mul(one_minus));
}
// exchange chemical potentials per lattice site: m1 = mu1 / n1, m2 = mu2 / n2 (in kT)
inline Series fh_mu1_per_site(const Series &phi, const Coeff &n1, const Coeff &n2, const Coeff &chi) {
  const Series a = n1.on(phi), b = n2.on(phi);
  return phi.mul(-1.0).add(1.0).log().div(a).add(a.reciprocal().sub(b.reciprocal()).mul(phi)).add(chi.on(phi).mul(phi.square()));
}
inline Series fh_mu2_per_site(const Series &phi, const Coeff &n1, const Coeff &n2, const Coeff &chi) {
  const Series a = n1.on(phi), b = n2.on(phi);
  const Series om = phi.mul(-1.0).add(1.0);
  return phi.log().div(b).add(b.reciprocal().sub(a.reciprocal()).mul(om)).add(chi.on(phi).mul(om.square()));
}
// spinodal interaction parameter chi_s(phi) = 1/2 (1/(n1 (1-phi)) + 1/(n2 phi))
inline Series fh_spinodal_chi(const Series &phi, const Coeff &n1, const Coeff &n2) {
  return phi.mul(-1.0).add(1.0).mul(n1.on(phi)).reciprocal().add(phi.mul(n2.on(phi)).reciprocal()).mul(0.5);
}
struct FloryHugginsCritical final {
  Series phi = pluss::series::undefined();
  Series chi = pluss::series::undefined();
};
inline FloryHugginsCritical fh_critical(const Series &n1, const Series &n2) {
  const Series s1 = n1.sqrt(), s2 = n2.sqrt();
  FloryHugginsCritical out;
  out.phi = s1.div(s1.add(s2)); // volume fraction of component 2: sqrt(n1)/(sqrt(n1)+sqrt(n2))
  out.chi = s1.reciprocal().add(s2.reciprocal()).square().mul(0.5);
  return out;
}
// The two spinodal compositions for chi above critical: roots of chi = 1/2 (1/(n1 (1-phi)) + 1/(n2 phi)), i.e. the quadratic
//   2 chi n1 n2 phi (1 - phi) = n2 phi + n1 (1 - phi)
struct FloryHugginsPair final {
  Series low = pluss::series::undefined();
  Series high = pluss::series::undefined();
};
inline FloryHugginsPair fh_spinodal_compositions(const Series &chi, const Series &n1, const Series &n2) {
  // -2 chi n1 n2 phi^2 + (2 chi n1 n2 - n2 + n1) phi - n1 = 0
  const Series aq = chi.mul(n1).mul(n2).mul(-2.0);
  const Series bq = chi.mul(n1).mul(n2).mul(2.0).sub(n2).add(n1);
  const Series cq = n1.mul(-1.0);
  const Series disc = bq.square().sub(aq.mul(cq).mul(4.0)).clamp(0.0, 1e300).sqrt();
  const Series r1 = bq.mul(-1.0).add(disc).div(aq.mul(2.0)), r2 = bq.mul(-1.0).sub(disc).div(aq.mul(2.0));
  FloryHugginsPair out;
  out.low = pluss::series::where(r1.lt(r2), r1, r2);
  out.high = pluss::series::where(r1.lt(r2), r2, r1);
  return out;
}
// Binodal (coexisting) compositions for chi above critical.
//
// Work in the logit u = ln(phi / (1 - phi)) of the volume fraction phi of the component with the longer chains (the roles are swapped for
// a lane with n1 > n2 and swapped back at the end), so a dilute phase of any smallness (phi = 1e-30 for long chains far above the critical
// point) and a nearly pure phase are both resolved; a composition below the smallest double (u < -745) is returned as 0. With the free
// energy f(phi) per site and f' = mu2 - mu1, the coexistence is the double tangent  f'(a) = f'(b),  f(b) - f(a) = f'(b) (b - a).
//   1. f' rises on (0, spinodal low), falls between the spinodals and rises again above spinodal high; the two spinodal logits and the largest
//      b whose level f'(b) still meets the low branch (f'(b_max) = f'(spinodal low)) are found by bisection (`stages` halvings each).
//   2. For b in [spinodal high, b_max] the partner a(b) is the point of the low branch at the level f'(b) (bisection), and
//      A(b) = f(b) - f(a) - f'(b)(b - a) = integral of (f' - f'(b)) over [a, b] falls strictly with b (its slope is -f''(b)(b - a) < 0), from
//      A > 0 at the spinodal to A < 0 at b_max, so the coexisting b is the unique root, found by bisection.
//   3. `newton_iterations` damped Newton steps on the equal-chemical-potential conditions, divided by the gap (so the trivial root a = b is not
//      a root), polish the result to rounding; near the critical point the start is the Landau expansion about it instead.
namespace detail {
// Mixtures solved together by one block of the search and polish. A long batch is cut into blocks of this size that run side by side on
// the cores; each block stays in cache, and the values equal those of one long call because every mixture is solved on its own.
inline constexpr std::int64_t binodal_block = 2048;
inline FloryHugginsPair fh_binodal_block(const Series &chi, const Series &n1, const Series &n2, int stages, int newton_iterations);
} // namespace detail

inline FloryHugginsPair fh_binodal(const Series &chi, const Series &n1, const Series &n2, int stages = 24, int newton_iterations = 40) {
  const Series shape_source = chi.mul(0.0).add(n1.mul(0.0)).add(n2.mul(0.0));
  const std::int64_t count = shape_source.numel();
  if (count <= 2 * detail::binodal_block) return detail::fh_binodal_block(chi, n1, n2, stages, newton_iterations);
  std::vector<std::int64_t> shape;
  for (std::int64_t axis = 0; axis < shape_source.dim(); ++axis) shape.push_back(shape_source.size(axis));
  const auto lanes = [&](const Series &x) { return x.expand(shape, true).contiguous().reshape({count}); };
  const Series c = lanes(chi), a = lanes(n1), b = lanes(n2);
  const std::int64_t blocks = (count + detail::binodal_block - 1) / detail::binodal_block;
  const std::vector<FloryHugginsPair> parts = pluss::tils::parfor(blocks, [&](std::int64_t i) {
    const std::int64_t first = i * detail::binodal_block, last = std::min(count, first + detail::binodal_block);
    return detail::fh_binodal_block(c.slice(0, first, last, 1), a.slice(0, first, last, 1), b.slice(0, first, last, 1), stages, newton_iterations);
  });
  std::vector<Series> low, high;
  for (const FloryHugginsPair &part : parts) { low.push_back(part.low); high.push_back(part.high); }
  const auto join = [&](const std::vector<Series> &pieces) {
    return pieces.front().unite(std::vector<Series>(pieces.begin() + 1, pieces.end()), 0).reshape(shape);
  };
  FloryHugginsPair out;
  out.low = join(low);
  out.high = join(high);
  return out;
}

namespace detail {
inline FloryHugginsPair fh_binodal_block(const Series &chi, const Series &n1, const Series &n2, int stages, int newton_iterations) {
  const Series swapped = n1.gt(n2);
  const Series m1 = pluss::series::where(swapped, n2, n1), m2 = pluss::series::where(swapped, n1, n2); // m1 <= m2
  const auto crit = fh_critical(m1, m2);
  const Series x = chi.sub(crit.chi); // > 0 where the mixture separates
  const Series zero = chi.mul(0.0);
  const double reach = 4000.0; // largest |logit| searched (exp(-4000) underflows to 0 anyway)
  const auto softplus = [](const Series &u) { return u.clamp(0.0, 1e300).add(u.abs().mul(-1.0).exp().log1p()); };
  // f', its slope in u, and f, as functions of the logit u (p = phi, q = 1 - phi)
  const auto fprime = [&](const Series &u) {
    const Series p = u.sigmoid();
    return softplus(u).div(m1).sub(softplus(u.mul(-1.0)).div(m2)).add(m2.reciprocal().sub(m1.reciprocal())).add(chi.mul(p.mul(-2.0).add(1.0)));
  };
  const auto slope = [&](const Series &u) {
    const Series p = u.sigmoid(), q = u.mul(-1.0).sigmoid();
    return q.div(m2).add(p.div(m1)).sub(chi.mul(p).mul(q).mul(2.0));
  };
  const auto energy = [&](const Series &u) {
    const Series p = u.sigmoid(), q = u.mul(-1.0).sigmoid();
    return q.mul(softplus(u)).div(m1).mul(-1.0).sub(p.mul(softplus(u.mul(-1.0))).div(m2)).add(chi.mul(p).mul(q));
  };
  // root of h on [lo, hi] by `stages` halvings; `rising` says h goes from negative to positive across the bracket
  const auto bisect = [&](const std::function<Series(const Series &)> &h, Series lo, Series hi, bool rising) {
    for (int it = 0; it < stages; ++it) {
      const Series mid = lo.add(hi).mul(0.5);
      const Series above = h(mid).gt(0.0);
      const Series go_low = rising ? above : above.logical_not(); // the root lies below mid
      hi = pluss::series::where(go_low, mid, hi);
      lo = pluss::series::where(go_low, lo, mid);
    }
    return lo.add(hi).mul(0.5);
  };
  const Series u_c = m1.div(m2).log().mul(0.5);
  const Series far = zero.add(reach);
  const Series u_sl = bisect(slope, far.mul(-1.0), u_c, false);
  const Series u_sh = bisect(slope, u_c, far, true);
  const Series f_max = fprime(u_sl);
  const Series u_bmax = bisect([&](const Series &u) { return fprime(u).sub(f_max); }, u_sh, far, true);
  const auto partner = [&](const Series &u_b) {
    const Series level = fprime(u_b);
    return bisect([&](const Series &u) { return fprime(u).sub(level); }, far.mul(-1.0), u_sl, true);
  };
  Series lo = u_sh, hi = u_bmax;
  for (int it = 0; it < stages; ++it) {
    const Series mid = lo.add(hi).mul(0.5);
    const Series u_a = partner(mid);
    const Series area = energy(mid).sub(energy(u_a)).sub(fprime(mid).mul(mid.sigmoid().sub(u_a.sigmoid())));
    const Series positive = area.gt(0.0);
    lo = pluss::series::where(positive, mid, lo);
    hi = pluss::series::where(positive, hi, mid);
  }
  const Series u_b0 = lo.add(hi).mul(0.5), u_a0 = partner(u_b0);
  // start of the polish: the bracketed double tangent, or the Landau expansion where chi is within 1e-3 (relative) of critical,
  // f = -(chi - chi_c) d^2 + f4 d^4 / 24  =>  d^2 = 12 (chi - chi_c) / f4
  const Series phic = crit.phi;
  const Series f4 = m1.mul(phic.mul(-1.0).add(1.0).pow(3.0)).reciprocal().add(m2.mul(phic.pow(3.0)).reciprocal()).mul(2.0);
  const Series delta = x.mul(12.0).div(f4).clamp(0.0, 1e300).sqrt();
  const Series near = x.lt(crit.chi.mul(1e-3));
  const Series g_landau = delta.div(phic.mul(phic.mul(-1.0).add(1.0))).clamp(1e-9, 5.0);
  Series c = pluss::series::where(near, u_c, u_a0.add(u_b0).mul(0.5));
  Series g = pluss::series::where(near, g_landau, u_b0.sub(u_a0).mul(0.5).clamp(1e-9, 1e300));
  for (int it = 0; it < newton_iterations; ++it) {
    const Series ua = c.sub(g), ub = c.add(g);
    const Series g2 = g.mul(2.0);
    const Series pa = ua.sigmoid(), pb = ub.sigmoid(), qa = ua.mul(-1.0).sigmoid(), qb = ub.mul(-1.0).sigmoid();
    const auto mu1 = [&](const Series &u, const Series &p) { return softplus(u).div(m1).mul(-1.0).add(m1.reciprocal().sub(m2.reciprocal()).mul(p)).add(chi.mul(p.square())); };
    const auto mu2 = [&](const Series &u, const Series &q) { return softplus(u.mul(-1.0)).div(m2).mul(-1.0).add(m2.reciprocal().sub(m1.reciprocal()).mul(q)).add(chi.mul(q.square())); };
    const Series f1 = mu1(ub, pb).sub(mu1(ua, pa)).div(g2);
    const Series f2 = mu2(ub, qb).sub(mu2(ua, qa)).div(g2);
    // d mu / d u = phi (1 - phi) d mu / d phi, written without the division by (1 - phi) or phi
    const auto d1 = [&](const Series &p, const Series &q) { return p.div(m1).mul(-1.0).add(p.mul(q).mul(m1.reciprocal().sub(m2.reciprocal()))).add(chi.mul(p.square()).mul(q).mul(2.0)); };
    const auto d2 = [&](const Series &p, const Series &q) { return q.div(m2).sub(p.mul(q).mul(m2.reciprocal().sub(m1.reciprocal()))).sub(chi.mul(p).mul(q.square()).mul(2.0)); };
    const Series d1a = d1(pa, qa), d1b = d1(pb, qb), d2a = d2(pa, qa), d2b = d2(pb, qb);
    const Series j11 = d1b.sub(d1a).div(g2), j21 = d2b.sub(d2a).div(g2);                                // dF/dc
    const Series j12 = d1a.add(d1b).div(g2).sub(f1.div(g)), j22 = d2a.add(d2b).div(g2).sub(f2.div(g)); // dF/dg
    const Series det0 = j11.mul(j22).sub(j12.mul(j21));
    const Series det = pluss::series::where(det0.abs().lt(1e-300), det0.mul(0.0).add(1e-300), det0);
    Series dc = f1.mul(j22).sub(f2.mul(j12)).div(det);
    const Series span = g.add(4.0), travel = dc.abs();
    dc = dc.mul(pluss::series::where(travel.gt(span), span.div(travel), travel.mul(0.0).add(1.0)));
    const Series dg = j11.mul(f2).sub(j21.mul(f1)).div(det);
    Series ng = g.sub(dg);
    const Series low_bound = g.mul(0.2), high_bound = g.mul(5.0).add(1e-6);
    ng = pluss::series::where(ng.lt(low_bound), low_bound, ng);
    ng = pluss::series::where(ng.gt(high_bound), high_bound, ng);
    c = c.sub(dc);
    g = ng;
  }
  // a lane at or below the critical chi does not separate: both compositions are the critical one
  const Series lo_logit = pluss::series::where(x.gt(0.0), c.sub(g), u_c), hi_logit = pluss::series::where(x.gt(0.0), c.add(g), u_c);
  // component 2 is the longer chain unless the lane was swapped, then its fraction is 1 - phi (the sigmoid of the negated logit)
  FloryHugginsPair out;
  out.low = pluss::series::where(swapped, hi_logit.mul(-1.0).sigmoid(), lo_logit.sigmoid());
  out.high = pluss::series::where(swapped, lo_logit.mul(-1.0).sigmoid(), hi_logit.sigmoid());
  return out;
}
} // namespace detail

} // namespace pluss::subsp::natsci::chemistry::polymers
