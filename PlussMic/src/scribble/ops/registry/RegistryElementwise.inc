// R2: per-field operations. The block between the markers is generated from one table by
// tools/gen_registry_fieldwise.py (edit the table, not the block); every operation is a Catalog call for the typed fields and a Slot call (under the resolved
// kinds policy) for fields of mixed kinds, joined by detail::RegistryAccess::fieldwise.

using pluss::kindle::Catalog;

// BEGIN generated: fieldwise (tools/gen_registry_fieldwise.py)
namespace {
Registry add_0(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::add",
       [=](const Catalog& c) { return c.add(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.add(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::add(double other) const { return add_0(*this, other, std::nullopt); }
Registry Registry::add(double other, const Policy::Kinds& kinds) const { return add_0(*this, other, kinds); }

namespace {
Registry radd_1(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::radd",
       [=](const Catalog& c) { return c.radd(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.radd(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::radd(double other) const { return radd_1(*this, other, std::nullopt); }
Registry Registry::radd(double other, const Policy::Kinds& kinds) const { return radd_1(*this, other, kinds); }

namespace {
Registry sub_2(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sub",
       [=](const Catalog& c) { return c.sub(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sub(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sub(double other) const { return sub_2(*this, other, std::nullopt); }
Registry Registry::sub(double other, const Policy::Kinds& kinds) const { return sub_2(*this, other, kinds); }

namespace {
Registry rsub_3(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rsub",
       [=](const Catalog& c) { return c.rsub(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rsub(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rsub(double other) const { return rsub_3(*this, other, std::nullopt); }
Registry Registry::rsub(double other, const Policy::Kinds& kinds) const { return rsub_3(*this, other, kinds); }

namespace {
Registry mul_4(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::mul",
       [=](const Catalog& c) { return c.mul(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.mul(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::mul(double other) const { return mul_4(*this, other, std::nullopt); }
Registry Registry::mul(double other, const Policy::Kinds& kinds) const { return mul_4(*this, other, kinds); }

namespace {
Registry rmul_5(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rmul",
       [=](const Catalog& c) { return c.rmul(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rmul(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rmul(double other) const { return rmul_5(*this, other, std::nullopt); }
Registry Registry::rmul(double other, const Policy::Kinds& kinds) const { return rmul_5(*this, other, kinds); }

namespace {
Registry div_6(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::div",
       [=](const Catalog& c) { return c.div(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.div(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::div(double other) const { return div_6(*this, other, std::nullopt); }
Registry Registry::div(double other, const Policy::Kinds& kinds) const { return div_6(*this, other, kinds); }

namespace {
Registry rdiv_7(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rdiv",
       [=](const Catalog& c) { return c.rdiv(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rdiv(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rdiv(double other) const { return rdiv_7(*this, other, std::nullopt); }
Registry Registry::rdiv(double other, const Policy::Kinds& kinds) const { return rdiv_7(*this, other, kinds); }

namespace {
Registry truediv_8(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::truediv",
       [=](const Catalog& c) { return c.truediv(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.truediv(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::truediv(double other) const { return truediv_8(*this, other, std::nullopt); }
Registry Registry::truediv(double other, const Policy::Kinds& kinds) const { return truediv_8(*this, other, kinds); }

namespace {
Registry rtruediv_9(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rtruediv",
       [=](const Catalog& c) { return c.rtruediv(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rtruediv(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rtruediv(double other) const { return rtruediv_9(*this, other, std::nullopt); }
Registry Registry::rtruediv(double other, const Policy::Kinds& kinds) const { return rtruediv_9(*this, other, kinds); }

namespace {
Registry floordiv_10(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::floordiv",
       [=](const Catalog& c) { return c.floordiv(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.floordiv(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::floordiv(double other) const { return floordiv_10(*this, other, std::nullopt); }
Registry Registry::floordiv(double other, const Policy::Kinds& kinds) const { return floordiv_10(*this, other, kinds); }

namespace {
Registry rfloordiv_11(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rfloordiv",
       [=](const Catalog& c) { return c.rfloordiv(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rfloordiv(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rfloordiv(double other) const { return rfloordiv_11(*this, other, std::nullopt); }
Registry Registry::rfloordiv(double other, const Policy::Kinds& kinds) const { return rfloordiv_11(*this, other, kinds); }

namespace {
Registry mod_12(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::mod",
       [=](const Catalog& c) { return c.mod(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.mod(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::mod(double other) const { return mod_12(*this, other, std::nullopt); }
Registry Registry::mod(double other, const Policy::Kinds& kinds) const { return mod_12(*this, other, kinds); }

namespace {
Registry rmod_13(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rmod",
       [=](const Catalog& c) { return c.rmod(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rmod(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rmod(double other) const { return rmod_13(*this, other, std::nullopt); }
Registry Registry::rmod(double other, const Policy::Kinds& kinds) const { return rmod_13(*this, other, kinds); }

namespace {
Registry pow_14(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::pow",
       [=](const Catalog& c) { return c.pow(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.pow(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::pow(double other) const { return pow_14(*this, other, std::nullopt); }
Registry Registry::pow(double other, const Policy::Kinds& kinds) const { return pow_14(*this, other, kinds); }

namespace {
Registry rpow_15(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rpow",
       [=](const Catalog& c) { return c.rpow(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rpow(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rpow(double other) const { return rpow_15(*this, other, std::nullopt); }
Registry Registry::rpow(double other, const Policy::Kinds& kinds) const { return rpow_15(*this, other, kinds); }

namespace {
Registry round_16(const Registry& self, std::int64_t decimals, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::round",
       [=](const Catalog& c) { return c.round(decimals); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.round(decimals, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::round(std::int64_t decimals) const { return round_16(*this, decimals, std::nullopt); }
Registry Registry::round(std::int64_t decimals, const Policy::Kinds& kinds) const { return round_16(*this, decimals, kinds); }

namespace {
Registry abs_17(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::abs",
       [=](const Catalog& c) { return c.abs(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.abs(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::abs() const { return abs_17(*this, std::nullopt); }
Registry Registry::abs(const Policy::Kinds& kinds) const { return abs_17(*this, kinds); }

namespace {
Registry log_18(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::log",
       [=](const Catalog& c) { return c.log(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.log(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::log() const { return log_18(*this, std::nullopt); }
Registry Registry::log(const Policy::Kinds& kinds) const { return log_18(*this, kinds); }

namespace {
Registry exp_19(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::exp",
       [=](const Catalog& c) { return c.exp(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.exp(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::exp() const { return exp_19(*this, std::nullopt); }
Registry Registry::exp(const Policy::Kinds& kinds) const { return exp_19(*this, kinds); }

namespace {
Registry sqrt_20(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sqrt",
       [=](const Catalog& c) { return c.sqrt(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sqrt(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sqrt() const { return sqrt_20(*this, std::nullopt); }
Registry Registry::sqrt(const Policy::Kinds& kinds) const { return sqrt_20(*this, kinds); }

namespace {
Registry sin_21(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sin",
       [=](const Catalog& c) { return c.sin(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sin(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sin() const { return sin_21(*this, std::nullopt); }
Registry Registry::sin(const Policy::Kinds& kinds) const { return sin_21(*this, kinds); }

namespace {
Registry cos_22(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cos",
       [=](const Catalog& c) { return c.cos(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cos(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cos() const { return cos_22(*this, std::nullopt); }
Registry Registry::cos(const Policy::Kinds& kinds) const { return cos_22(*this, kinds); }

namespace {
Registry tan_23(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::tan",
       [=](const Catalog& c) { return c.tan(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.tan(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::tan() const { return tan_23(*this, std::nullopt); }
Registry Registry::tan(const Policy::Kinds& kinds) const { return tan_23(*this, kinds); }

namespace {
Registry asin_24(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::asin",
       [=](const Catalog& c) { return c.asin(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.asin(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::asin() const { return asin_24(*this, std::nullopt); }
Registry Registry::asin(const Policy::Kinds& kinds) const { return asin_24(*this, kinds); }

namespace {
Registry acos_25(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::acos",
       [=](const Catalog& c) { return c.acos(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.acos(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::acos() const { return acos_25(*this, std::nullopt); }
Registry Registry::acos(const Policy::Kinds& kinds) const { return acos_25(*this, kinds); }

namespace {
Registry atan_26(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::atan",
       [=](const Catalog& c) { return c.atan(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.atan(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::atan() const { return atan_26(*this, std::nullopt); }
Registry Registry::atan(const Policy::Kinds& kinds) const { return atan_26(*this, kinds); }

namespace {
Registry sinh_27(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sinh",
       [=](const Catalog& c) { return c.sinh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sinh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sinh() const { return sinh_27(*this, std::nullopt); }
Registry Registry::sinh(const Policy::Kinds& kinds) const { return sinh_27(*this, kinds); }

namespace {
Registry cosh_28(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cosh",
       [=](const Catalog& c) { return c.cosh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cosh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cosh() const { return cosh_28(*this, std::nullopt); }
Registry Registry::cosh(const Policy::Kinds& kinds) const { return cosh_28(*this, kinds); }

namespace {
Registry tanh_29(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::tanh",
       [=](const Catalog& c) { return c.tanh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.tanh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::tanh() const { return tanh_29(*this, std::nullopt); }
Registry Registry::tanh(const Policy::Kinds& kinds) const { return tanh_29(*this, kinds); }

namespace {
Registry floor_30(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::floor",
       [=](const Catalog& c) { return c.floor(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.floor(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::floor() const { return floor_30(*this, std::nullopt); }
Registry Registry::floor(const Policy::Kinds& kinds) const { return floor_30(*this, kinds); }

namespace {
Registry ceil_31(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ceil",
       [=](const Catalog& c) { return c.ceil(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ceil(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::ceil() const { return ceil_31(*this, std::nullopt); }
Registry Registry::ceil(const Policy::Kinds& kinds) const { return ceil_31(*this, kinds); }

namespace {
Registry trunc_32(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::trunc",
       [=](const Catalog& c) { return c.trunc(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.trunc(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::trunc() const { return trunc_32(*this, std::nullopt); }
Registry Registry::trunc(const Policy::Kinds& kinds) const { return trunc_32(*this, kinds); }

namespace {
Registry sign_33(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sign",
       [=](const Catalog& c) { return c.sign(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sign(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sign() const { return sign_33(*this, std::nullopt); }
Registry Registry::sign(const Policy::Kinds& kinds) const { return sign_33(*this, kinds); }

namespace {
Registry log10_34(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::log10",
       [=](const Catalog& c) { return c.log10(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.log10(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::log10() const { return log10_34(*this, std::nullopt); }
Registry Registry::log10(const Policy::Kinds& kinds) const { return log10_34(*this, kinds); }

namespace {
Registry log2_35(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::log2",
       [=](const Catalog& c) { return c.log2(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.log2(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::log2() const { return log2_35(*this, std::nullopt); }
Registry Registry::log2(const Policy::Kinds& kinds) const { return log2_35(*this, kinds); }

namespace {
Registry log1p_36(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::log1p",
       [=](const Catalog& c) { return c.log1p(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.log1p(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::log1p() const { return log1p_36(*this, std::nullopt); }
Registry Registry::log1p(const Policy::Kinds& kinds) const { return log1p_36(*this, kinds); }

namespace {
Registry expm1_37(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::expm1",
       [=](const Catalog& c) { return c.expm1(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.expm1(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::expm1() const { return expm1_37(*this, std::nullopt); }
Registry Registry::expm1(const Policy::Kinds& kinds) const { return expm1_37(*this, kinds); }

namespace {
Registry asinh_38(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::asinh",
       [=](const Catalog& c) { return c.asinh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.asinh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::asinh() const { return asinh_38(*this, std::nullopt); }
Registry Registry::asinh(const Policy::Kinds& kinds) const { return asinh_38(*this, kinds); }

namespace {
Registry acosh_39(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::acosh",
       [=](const Catalog& c) { return c.acosh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.acosh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::acosh() const { return acosh_39(*this, std::nullopt); }
Registry Registry::acosh(const Policy::Kinds& kinds) const { return acosh_39(*this, kinds); }

namespace {
Registry atanh_40(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::atanh",
       [=](const Catalog& c) { return c.atanh(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.atanh(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::atanh() const { return atanh_40(*this, std::nullopt); }
Registry Registry::atanh(const Policy::Kinds& kinds) const { return atanh_40(*this, kinds); }

namespace {
Registry reciprocal_41(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::reciprocal",
       [=](const Catalog& c) { return c.reciprocal(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.reciprocal(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::reciprocal() const { return reciprocal_41(*this, std::nullopt); }
Registry Registry::reciprocal(const Policy::Kinds& kinds) const { return reciprocal_41(*this, kinds); }

namespace {
Registry erf_42(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::erf",
       [=](const Catalog& c) { return c.erf(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.erf(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::erf() const { return erf_42(*this, std::nullopt); }
Registry Registry::erf(const Policy::Kinds& kinds) const { return erf_42(*this, kinds); }

namespace {
Registry erfc_43(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::erfc",
       [=](const Catalog& c) { return c.erfc(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.erfc(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::erfc() const { return erfc_43(*this, std::nullopt); }
Registry Registry::erfc(const Policy::Kinds& kinds) const { return erfc_43(*this, kinds); }

namespace {
Registry lgamma_44(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::lgamma",
       [=](const Catalog& c) { return c.lgamma(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.lgamma(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::lgamma() const { return lgamma_44(*this, std::nullopt); }
Registry Registry::lgamma(const Policy::Kinds& kinds) const { return lgamma_44(*this, kinds); }

namespace {
Registry sigmoid_45(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::sigmoid",
       [=](const Catalog& c) { return c.sigmoid(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.sigmoid(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::sigmoid() const { return sigmoid_45(*this, std::nullopt); }
Registry Registry::sigmoid(const Policy::Kinds& kinds) const { return sigmoid_45(*this, kinds); }

namespace {
Registry cbrt_46(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cbrt",
       [=](const Catalog& c) { return c.cbrt(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cbrt(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cbrt() const { return cbrt_46(*this, std::nullopt); }
Registry Registry::cbrt(const Policy::Kinds& kinds) const { return cbrt_46(*this, kinds); }

namespace {
Registry exp2_47(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::exp2",
       [=](const Catalog& c) { return c.exp2(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.exp2(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::exp2() const { return exp2_47(*this, std::nullopt); }
Registry Registry::exp2(const Policy::Kinds& kinds) const { return exp2_47(*this, kinds); }

namespace {
Registry logit_48(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::logit",
       [=](const Catalog& c) { return c.logit(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.logit(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::logit() const { return logit_48(*this, std::nullopt); }
Registry Registry::logit(const Policy::Kinds& kinds) const { return logit_48(*this, kinds); }

namespace {
Registry frac_49(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::frac",
       [=](const Catalog& c) { return c.frac(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.frac(kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::frac() const { return frac_49(*this, std::nullopt); }
Registry Registry::frac(const Policy::Kinds& kinds) const { return frac_49(*this, kinds); }

namespace {
Registry clip_50(const Registry& self, double min_value, double max_value, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::clip",
       [=](const Catalog& c) { return c.clip(min_value, max_value); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.clip(min_value, max_value, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::clip(double min_value, double max_value) const { return clip_50(*this, min_value, max_value, std::nullopt); }
Registry Registry::clip(double min_value, double max_value, const Policy::Kinds& kinds) const { return clip_50(*this, min_value, max_value, kinds); }

namespace {
Registry cumsum_51(const Registry& self, bool skip_nulls, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cumsum",
       [=](const Catalog& c) { return c.cumsum(skip_nulls); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cumsum(skip_nulls, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cumsum(bool skip_nulls) const { return cumsum_51(*this, skip_nulls, std::nullopt); }
Registry Registry::cumsum(bool skip_nulls, const Policy::Kinds& kinds) const { return cumsum_51(*this, skip_nulls, kinds); }

namespace {
Registry cumprod_52(const Registry& self, bool skip_nulls, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cumprod",
       [=](const Catalog& c) { return c.cumprod(skip_nulls); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cumprod(skip_nulls, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cumprod(bool skip_nulls) const { return cumprod_52(*this, skip_nulls, std::nullopt); }
Registry Registry::cumprod(bool skip_nulls, const Policy::Kinds& kinds) const { return cumprod_52(*this, skip_nulls, kinds); }

namespace {
Registry cummin_53(const Registry& self, bool skip_nulls, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cummin",
       [=](const Catalog& c) { return c.cummin(skip_nulls); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cummin(skip_nulls, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cummin(bool skip_nulls) const { return cummin_53(*this, skip_nulls, std::nullopt); }
Registry Registry::cummin(bool skip_nulls, const Policy::Kinds& kinds) const { return cummin_53(*this, skip_nulls, kinds); }

namespace {
Registry cummax_54(const Registry& self, bool skip_nulls, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::cummax",
       [=](const Catalog& c) { return c.cummax(skip_nulls); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.cummax(skip_nulls, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::cummax(bool skip_nulls) const { return cummax_54(*this, skip_nulls, std::nullopt); }
Registry Registry::cummax(bool skip_nulls, const Policy::Kinds& kinds) const { return cummax_54(*this, skip_nulls, kinds); }

namespace {
Registry scan_55(const Registry& self, pluss::table::ScanStatistic statistic, bool skip_nulls, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::scan",
       [=](const Catalog& c) { return c.scan(statistic, skip_nulls); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.scan(statistic, skip_nulls, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::scan(pluss::table::ScanStatistic statistic, bool skip_nulls) const { return scan_55(*this, statistic, skip_nulls, std::nullopt); }
Registry Registry::scan(pluss::table::ScanStatistic statistic, bool skip_nulls, const Policy::Kinds& kinds) const { return scan_55(*this, statistic, skip_nulls, kinds); }

namespace {
Registry rank_56(const Registry& self, pluss::table::RankTieRule ties, pluss::table::RankNullRule nulls, bool ascending, bool percentage, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::rank",
       [=](const Catalog& c) { return c.rank(ties, nulls, ascending, percentage); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.rank(ties, nulls, ascending, percentage, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::rank(pluss::table::RankTieRule ties, pluss::table::RankNullRule nulls, bool ascending, bool percentage) const { return rank_56(*this, ties, nulls, ascending, percentage, std::nullopt); }
Registry Registry::rank(pluss::table::RankTieRule ties, pluss::table::RankNullRule nulls, bool ascending, bool percentage, const Policy::Kinds& kinds) const { return rank_56(*this, ties, nulls, ascending, percentage, kinds); }

namespace {
Registry eq_57(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::eq",
       [=](const Catalog& c) { return c.eq(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.eq(other); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::eq(double other) const { return eq_57(*this, other, std::nullopt); }

namespace {
Registry eq_58(const Registry& self, std::string_view other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::eq",
       [=](const Catalog& c) { return c.eq(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.eq(other); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::eq(std::string_view other) const { return eq_58(*this, other, std::nullopt); }

namespace {
Registry ne_59(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ne",
       [=](const Catalog& c) { return c.ne(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ne(other); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::ne(double other) const { return ne_59(*this, other, std::nullopt); }

namespace {
Registry ne_60(const Registry& self, std::string_view other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ne",
       [=](const Catalog& c) { return c.ne(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ne(other); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::ne(std::string_view other) const { return ne_60(*this, other, std::nullopt); }

namespace {
Registry ge_61(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ge",
       [=](const Catalog& c) { return c.ge(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ge(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::ge(double other) const { return ge_61(*this, other, std::nullopt); }
Registry Registry::ge(double other, const Policy::Kinds& kinds) const { return ge_61(*this, other, kinds); }

namespace {
Registry ge_62(const Registry& self, std::string_view other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ge",
       [=](const Catalog& c) { return c.ge(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ge(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::ge(std::string_view other) const { return ge_62(*this, other, std::nullopt); }
Registry Registry::ge(std::string_view other, const Policy::Kinds& kinds) const { return ge_62(*this, other, kinds); }

namespace {
Registry le_63(const Registry& self, double other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::le",
       [=](const Catalog& c) { return c.le(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.le(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::le(double other) const { return le_63(*this, other, std::nullopt); }
Registry Registry::le(double other, const Policy::Kinds& kinds) const { return le_63(*this, other, kinds); }

namespace {
Registry le_64(const Registry& self, std::string_view other, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::le",
       [=](const Catalog& c) { return c.le(other); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.le(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::le(std::string_view other) const { return le_64(*this, other, std::nullopt); }
Registry Registry::le(std::string_view other, const Policy::Kinds& kinds) const { return le_64(*this, other, kinds); }

namespace {
Registry lt_65(const Registry& self, double other, bool strict, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::lt",
       [=](const Catalog& c) { return c.lt(other, strict); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return strict ? s.lt(other, kk) : s.le(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::lt(double other, bool strict) const { return lt_65(*this, other, strict, std::nullopt); }
Registry Registry::lt(double other, bool strict, const Policy::Kinds& kinds) const { return lt_65(*this, other, strict, kinds); }

namespace {
Registry lt_66(const Registry& self, std::string_view other, bool strict, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::lt",
       [=](const Catalog& c) { return c.lt(other, strict); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return strict ? s.lt(other, kk) : s.le(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::lt(std::string_view other, bool strict) const { return lt_66(*this, other, strict, std::nullopt); }
Registry Registry::lt(std::string_view other, bool strict, const Policy::Kinds& kinds) const { return lt_66(*this, other, strict, kinds); }

namespace {
Registry gt_67(const Registry& self, double other, bool strict, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::gt",
       [=](const Catalog& c) { return c.gt(other, strict); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return strict ? s.gt(other, kk) : s.ge(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::gt(double other, bool strict) const { return gt_67(*this, other, strict, std::nullopt); }
Registry Registry::gt(double other, bool strict, const Policy::Kinds& kinds) const { return gt_67(*this, other, strict, kinds); }

namespace {
Registry gt_68(const Registry& self, std::string_view other, bool strict, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::gt",
       [=](const Catalog& c) { return c.gt(other, strict); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return strict ? s.gt(other, kk) : s.ge(other, kk); },
       true, {}},
      kinds);
}
}  // namespace

Registry Registry::gt(std::string_view other, bool strict) const { return gt_68(*this, other, strict, std::nullopt); }
Registry Registry::gt(std::string_view other, bool strict, const Policy::Kinds& kinds) const { return gt_68(*this, other, strict, kinds); }

namespace {
Registry shift_69(const Registry& self, std::int64_t periods, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::shift",
       [=](const Catalog& c) { return c.shift(periods); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.shift(periods); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::shift(std::int64_t periods) const { return shift_69(*this, periods, std::nullopt); }

namespace {
Registry ffill_70(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::ffill",
       [=](const Catalog& c) { return c.ffill(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.ffill(); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::ffill() const { return ffill_70(*this, std::nullopt); }

namespace {
Registry bfill_71(const Registry& self, const std::optional<Policy::Kinds>& kinds) {
  
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::bfill",
       [=](const Catalog& c) { return c.bfill(); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.bfill(); },
       false, {}},
      kinds);
}
}  // namespace

Registry Registry::bfill() const { return bfill_71(*this, std::nullopt); }

namespace {
Registry interp_72(const Registry& self, pluss::msharp::RangeView::Of<std::string_view> fields, std::int64_t limit, const std::optional<Policy::Kinds>& kinds) {
  std::vector<std::string> only; for (const auto name : fields) only.emplace_back(name);
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::interp",
       [=](const Catalog& c) { return c.interp({}, limit); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.interp(limit, kk); },
       true, std::move(only)},
      kinds);
}
}  // namespace

Registry Registry::interp(pluss::msharp::RangeView::Of<std::string_view> fields, std::int64_t limit) const { return interp_72(*this, fields, limit, std::nullopt); }
Registry Registry::interp(pluss::msharp::RangeView::Of<std::string_view> fields, std::int64_t limit, const Policy::Kinds& kinds) const { return interp_72(*this, fields, limit, kinds); }

namespace {
Registry replace_73(const Registry& self, double from, double to, pluss::msharp::RangeView::Of<std::string_view> fields, const std::optional<Policy::Kinds>& kinds) {
  std::vector<std::string> only; for (const auto name : fields) only.emplace_back(name);
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::replace",
       [=](const Catalog& c) { return c.replace(from, to); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.replace(from, to, kk); },
       true, std::move(only)},
      kinds);
}
}  // namespace

Registry Registry::replace(double from, double to, pluss::msharp::RangeView::Of<std::string_view> fields) const { return replace_73(*this, from, to, fields, std::nullopt); }
Registry Registry::replace(double from, double to, pluss::msharp::RangeView::Of<std::string_view> fields, const Policy::Kinds& kinds) const { return replace_73(*this, from, to, fields, kinds); }

namespace {
Registry replace_74(const Registry& self, double from, pluss::null_t to, pluss::msharp::RangeView::Of<std::string_view> fields, const std::optional<Policy::Kinds>& kinds) {
  std::vector<std::string> only; for (const auto name : fields) only.emplace_back(name);
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::replace",
       [=](const Catalog& c) { return c.replace(from, to); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.replace(from, to, kk); },
       true, std::move(only)},
      kinds);
}
}  // namespace

Registry Registry::replace(double from, pluss::null_t to, pluss::msharp::RangeView::Of<std::string_view> fields) const { return replace_74(*this, from, to, fields, std::nullopt); }
Registry Registry::replace(double from, pluss::null_t to, pluss::msharp::RangeView::Of<std::string_view> fields, const Policy::Kinds& kinds) const { return replace_74(*this, from, to, fields, kinds); }

namespace {
Registry replace_75(const Registry& self, pluss::null_t from, double to, pluss::msharp::RangeView::Of<std::string_view> fields, const std::optional<Policy::Kinds>& kinds) {
  std::vector<std::string> only; for (const auto name : fields) only.emplace_back(name);
  return detail::RegistryAccess::fieldwise(
      self,
      {"Registry::replace",
       [=](const Catalog& c) { return c.replace(from, to); },
       [=](const Slot& s, const Policy::Kinds& kk) { (void)kk; return s.replace(from, to, kk); },
       true, std::move(only)},
      kinds);
}
}  // namespace

Registry Registry::replace(pluss::null_t from, double to, pluss::msharp::RangeView::Of<std::string_view> fields) const { return replace_75(*this, from, to, fields, std::nullopt); }
Registry Registry::replace(pluss::null_t from, double to, pluss::msharp::RangeView::Of<std::string_view> fields, const Policy::Kinds& kinds) const { return replace_75(*this, from, to, fields, kinds); }

// END generated: fieldwise

// -- fillnull: Catalog's rule for typed fields (a value fills the nulls of fields of its own kind, the others pass
// through); a field of mixed kinds takes it into every missing cell, whatever the other cells are.
namespace {
pluss::table::Shelf missing_mask(const Slot& s) { return s.isnull().tabelize(); }

Registry fill_missing(const Registry& self, std::string where, std::function<Catalog(const Catalog&)> typed,
                      std::function<Slot(const Slot&)> mixed) {
  return detail::RegistryAccess::fieldwise(
      self, {std::move(where), std::move(typed), [mixed](const Slot& s, const Policy::Kinds&) { return mixed(s); }, false, {}},
      std::nullopt);
}

// A slot of `n` copies of one cell, for the whole-cell put.
template <typename Value>
Slot copies(std::int64_t n, const Value& value) {
  return Slot(std::vector<SlotValue>(static_cast<std::size_t>(n), SlotValue(value)));
}
}  // namespace

Registry Registry::fillnull(double value) const {
  return fill_missing(*this, "Registry::fillnull", [=](const Catalog& c) { return c.fillnull(value); },
                      [=](const Slot& s) { return s.put(missing_mask(s), value); });
}
Registry Registry::fillnull(std::string_view value) const {
  const std::string text(value);
  return fill_missing(*this, "Registry::fillnull", [=](const Catalog& c) { return c.fillnull(std::string_view{text}); },
                      [=](const Slot& s) { return s.put(missing_mask(s), std::string_view{text}); });
}
Registry Registry::fillnull(const pluss::Timeline& value) const {
  return fill_missing(*this, "Registry::fillnull", [=](const Catalog& c) { return c.fillnull(value); },
                      [=](const Slot& s) { return s.put(missing_mask(s), copies(s.size(), value)); });
}
Registry Registry::fillnull(const pluss::Duration& value) const {
  return fill_missing(*this, "Registry::fillnull", [=](const Catalog& c) { return c.fillnull(value); },
                      [=](const Slot& s) { return s.put(missing_mask(s), copies(s.size(), value)); });
}
