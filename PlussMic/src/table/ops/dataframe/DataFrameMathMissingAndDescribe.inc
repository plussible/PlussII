namespace {

template <class Apply>
pluss::msharp::intrusive_ptr<detail::DataFrameImpl> dataframe_map_shelves_(const detail::DataFrameImpl& src,
                                                                           Apply&& apply) {
  std::vector<Shelf> out_cols;
  out_cols.reserve(src.columns_.size());
  for (const auto& col : src.columns_) {
    out_cols.push_back(apply(col));
  }
  return pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_);
}

template <class Apply>
pluss::msharp::intrusive_ptr<detail::DataFrameImpl> dataframe_zip_shelves_(const detail::DataFrameImpl& lhs,
                                                                           const detail::DataFrameImpl& rhs,
                                                                           std::string_view where,
                                                                           Apply&& apply) {
  PLUSS_CHECK(lhs.columns_.size() == rhs.columns_.size(),
              std::string(where) + ": feature counts must match");
  PLUSS_CHECK(lhs.cases_.size() == rhs.cases_.size(),
              std::string(where) + ": case counts must match");
  for (std::size_t i = 0; i < lhs.names_.size(); ++i) {
    PLUSS_CHECK(lhs.names_[i] == rhs.names_[i],
                std::string(where) + ": feature labels must match for positional logical operation");
  }
  std::vector<Shelf> out_cols;
  out_cols.reserve(lhs.columns_.size());
  for (std::size_t i = 0; i < lhs.columns_.size(); ++i) {
    out_cols.push_back(apply(lhs.columns_[i], rhs.columns_[i]));
  }
  return pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      lhs.names_, std::move(out_cols), lhs.cases_, lhs.title_, lhs.case_axis_);
}

std::string freq_label_name_token_(const std::vector<std::string>& names) {
  std::string out;
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (i > 0) {
      out.append("\x1F", 1);
    }
    out += names[i];
  }
  return out;
}

Shelf cast_shelf_target_(const Shelf& shelf,
                           ShelfCastTarget target,
                           const ShelfCastOptions& options = {}) {
  switch (target) {
    case ShelfCastTarget::Series:
      return shelf.cast(options).series();
    case ShelfCastTarget::Note:
      return shelf.cast(options).note();
    case ShelfCastTarget::Timeline:
      return shelf.cast(options).timeline();
    case ShelfCastTarget::Duration:
      return shelf.cast(options).duration();
  }
  PLUSS_FAIL("DataFrame::cast: unsupported cast target");
}

}  // namespace

DataFrame DataFrame::add(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Add, false);
}

DataFrame DataFrame::add(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Add);
}

DataFrame DataFrame::add(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Add);
}

DataFrame DataFrame::add(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Add, false);
}

DataFrame DataFrame::add(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Add, false, options);
}

DataFrame DataFrame::add(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return add(other, axis, options);
}

DataFrame DataFrame::sub(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Sub, false);
}

DataFrame DataFrame::sub(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Sub);
}

DataFrame DataFrame::sub(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Sub);
}

DataFrame DataFrame::sub(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Sub, false);
}

DataFrame DataFrame::sub(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Sub, false, options);
}

DataFrame DataFrame::sub(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return sub(other, axis, options);
}

DataFrame DataFrame::mul(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Mul, false);
}

DataFrame DataFrame::mul(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Mul);
}

DataFrame DataFrame::mul(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Mul);
}

DataFrame DataFrame::mul(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Mul, false);
}

DataFrame DataFrame::mul(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Mul, false, options);
}

DataFrame DataFrame::mul(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return mul(other, axis, options);
}

DataFrame DataFrame::div(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Div, false);
}

DataFrame DataFrame::div(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Div);
}

DataFrame DataFrame::div(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Div);
}

DataFrame DataFrame::div(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Div, false);
}

DataFrame DataFrame::div(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Div, false, options);
}

DataFrame DataFrame::div(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return div(other, axis, options);
}

DataFrame DataFrame::truediv(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::TrueDiv, false);
}

DataFrame DataFrame::truediv(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::TrueDiv);
}

DataFrame DataFrame::truediv(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::TrueDiv);
}

DataFrame DataFrame::truediv(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::TrueDiv, false);
}

DataFrame DataFrame::truediv(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::TrueDiv, false, options);
}

DataFrame DataFrame::truediv(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return truediv(other, axis, options);
}

DataFrame DataFrame::floordiv(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::FloorDiv, false);
}

DataFrame DataFrame::floordiv(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::FloorDiv);
}

DataFrame DataFrame::floordiv(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::FloorDiv);
}

DataFrame DataFrame::floordiv(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::FloorDiv, false);
}

DataFrame DataFrame::floordiv(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::FloorDiv, false, options);
}

DataFrame DataFrame::floordiv(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return floordiv(other, axis, options);
}

DataFrame DataFrame::mod(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Mod, false);
}

DataFrame DataFrame::mod(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Mod);
}

DataFrame DataFrame::mod(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Mod);
}

DataFrame DataFrame::mod(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Mod, false);
}

DataFrame DataFrame::mod(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Mod, false, options);
}

DataFrame DataFrame::mod(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return mod(other, axis, options);
}

DataFrame DataFrame::pow(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Pow, false);
}

DataFrame DataFrame::pow(const DataFrame& other) const {
  return dataframe_math_frame(*this, other, BinaryMathOp::Pow);
}

DataFrame DataFrame::pow(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_math_frame(*this, other, options, BinaryMathOp::Pow);
}

DataFrame DataFrame::pow(const Shelf& other, Axis axis) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Pow, false);
}

DataFrame DataFrame::pow(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_math_shelf(*this, other, axis, BinaryMathOp::Pow, false, options);
}

DataFrame DataFrame::pow(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return pow(other, axis, options);
}

DataFrame DataFrame::radd(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Add, true);
}

DataFrame DataFrame::rsub(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Sub, true);
}

DataFrame DataFrame::rmul(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Mul, true);
}

DataFrame DataFrame::rdiv(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Div, true);
}

DataFrame DataFrame::rtruediv(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::TrueDiv, true);
}

DataFrame DataFrame::rfloordiv(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::FloorDiv, true);
}

DataFrame DataFrame::rmod(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Mod, true);
}

DataFrame DataFrame::rpow(double other) const {
  return dataframe_math_scalar(*this, other, BinaryMathOp::Pow, true);
}

DataFrame DataFrame::eq(double other) const {
  return dataframe_cmp_scalar(*this, other, BinaryCmpOp::Eq);
}

DataFrame DataFrame::eq(std::string_view other) const {
  const auto text = std::string(other);
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.eq(text); }));
}

DataFrame DataFrame::eq(const DataFrame& other) const {
  return dataframe_cmp_frame(*this, other, BinaryCmpOp::Eq);
}

DataFrame DataFrame::eq(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_cmp_frame(*this, other, options, BinaryCmpOp::Eq);
}

DataFrame DataFrame::eq(const Shelf& other, Axis axis) const {
  return dataframe_cmp_shelf(*this, other, axis, BinaryCmpOp::Eq);
}

DataFrame DataFrame::eq(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_cmp_shelf(*this, other, axis, BinaryCmpOp::Eq, options);
}

DataFrame DataFrame::eq(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return eq(other, axis, options);
}

DataFrame DataFrame::ne(double other) const {
  return dataframe_cmp_scalar(*this, other, BinaryCmpOp::Ne);
}

DataFrame DataFrame::ne(std::string_view other) const {
  const auto text = std::string(other);
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.ne(text); }));
}

DataFrame DataFrame::ne(const DataFrame& other) const {
  return dataframe_cmp_frame(*this, other, BinaryCmpOp::Ne);
}

DataFrame DataFrame::ne(const DataFrame& other, const AlignOptions& options) const {
  return dataframe_cmp_frame(*this, other, options, BinaryCmpOp::Ne);
}

DataFrame DataFrame::ne(const Shelf& other, Axis axis) const {
  return dataframe_cmp_shelf(*this, other, axis, BinaryCmpOp::Ne);
}

DataFrame DataFrame::ne(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return dataframe_cmp_shelf(*this, other, axis, BinaryCmpOp::Ne, options);
}

DataFrame DataFrame::ne(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return ne(other, axis, options);
}

DataFrame DataFrame::lt(double other, bool strict) const {
  return dataframe_cmp_scalar(*this, other, strict ? BinaryCmpOp::Lt : BinaryCmpOp::Le);
}

DataFrame DataFrame::lt(std::string_view other, bool strict) const {
  const auto text = std::string(other);
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) {
    return strict ? col.lt(text) : col.le(text);
  }));
}

DataFrame DataFrame::lt(const DataFrame& other, bool strict) const {
  return dataframe_cmp_frame(*this, other, strict ? BinaryCmpOp::Lt : BinaryCmpOp::Le);
}

DataFrame DataFrame::lt(const DataFrame& other, const AlignOptions& options, bool strict) const {
  return dataframe_cmp_frame(*this, other, options, strict ? BinaryCmpOp::Lt : BinaryCmpOp::Le);
}

DataFrame DataFrame::lt(const Shelf& other, Axis axis, bool strict) const {
  return dataframe_cmp_shelf(*this, other, axis, strict ? BinaryCmpOp::Lt : BinaryCmpOp::Le);
}

DataFrame DataFrame::lt(const Shelf& other, Axis axis, const AlignOptions& options, bool strict) const {
  return dataframe_cmp_shelf(*this, other, axis, strict ? BinaryCmpOp::Lt : BinaryCmpOp::Le, options);
}

DataFrame DataFrame::lt(const Shelf& other, const AlignOptions& options, Axis axis, bool strict) const {
  return lt(other, axis, options, strict);
}

DataFrame DataFrame::le(double other) const {
  return lt(other, false);
}

DataFrame DataFrame::le(std::string_view other) const {
  return lt(other, false);
}

DataFrame DataFrame::le(const DataFrame& other) const {
  return lt(other, false);
}

DataFrame DataFrame::le(const DataFrame& other, const AlignOptions& options) const {
  return lt(other, options, false);
}

DataFrame DataFrame::le(const Shelf& other, Axis axis) const {
  return lt(other, axis, false);
}

DataFrame DataFrame::le(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return lt(other, axis, options, false);
}

DataFrame DataFrame::le(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return lt(other, axis, options, false);
}

DataFrame DataFrame::gt(double other, bool strict) const {
  return dataframe_cmp_scalar(*this, other, strict ? BinaryCmpOp::Gt : BinaryCmpOp::Ge);
}

DataFrame DataFrame::gt(std::string_view other, bool strict) const {
  const auto text = std::string(other);
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) {
    return strict ? col.gt(text) : col.ge(text);
  }));
}

DataFrame DataFrame::gt(const DataFrame& other, bool strict) const {
  return dataframe_cmp_frame(*this, other, strict ? BinaryCmpOp::Gt : BinaryCmpOp::Ge);
}

DataFrame DataFrame::gt(const DataFrame& other, const AlignOptions& options, bool strict) const {
  return dataframe_cmp_frame(*this, other, options, strict ? BinaryCmpOp::Gt : BinaryCmpOp::Ge);
}

DataFrame DataFrame::gt(const Shelf& other, Axis axis, bool strict) const {
  return dataframe_cmp_shelf(*this, other, axis, strict ? BinaryCmpOp::Gt : BinaryCmpOp::Ge);
}

DataFrame DataFrame::gt(const Shelf& other, Axis axis, const AlignOptions& options, bool strict) const {
  return dataframe_cmp_shelf(*this, other, axis, strict ? BinaryCmpOp::Gt : BinaryCmpOp::Ge, options);
}

DataFrame DataFrame::gt(const Shelf& other, const AlignOptions& options, Axis axis, bool strict) const {
  return gt(other, axis, options, strict);
}

DataFrame DataFrame::ge(double other) const {
  return gt(other, false);
}

DataFrame DataFrame::ge(std::string_view other) const {
  return gt(other, false);
}

DataFrame DataFrame::ge(const DataFrame& other) const {
  return gt(other, false);
}

DataFrame DataFrame::ge(const DataFrame& other, const AlignOptions& options) const {
  return gt(other, options, false);
}

DataFrame DataFrame::ge(const Shelf& other, Axis axis) const {
  return gt(other, axis, false);
}

DataFrame DataFrame::ge(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return gt(other, axis, options, false);
}

DataFrame DataFrame::ge(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return gt(other, axis, options, false);
}

DataFrame DataFrame::land(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::land(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.land(rhs); }));
}

DataFrame DataFrame::land(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.land(other); }));
}

DataFrame DataFrame::rand(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::rand(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.rand(rhs); }));
}

DataFrame DataFrame::rand(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.rand(other); }));
}

DataFrame DataFrame::lor(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::lor(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.lor(rhs); }));
}

DataFrame DataFrame::lor(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.lor(other); }));
}

DataFrame DataFrame::ror(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::ror(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.ror(rhs); }));
}

DataFrame DataFrame::ror(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.ror(other); }));
}

DataFrame DataFrame::lxor(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::lxor(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.lxor(rhs); }));
}

DataFrame DataFrame::lxor(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.lxor(other); }));
}

DataFrame DataFrame::rxor(const DataFrame& other) const {
  return DataFrame(dataframe_zip_shelves_(impl_ref_(), other.impl_ref_(), "DataFrame::rxor(DataFrame)",
                                          [](const Shelf& lhs, const Shelf& rhs) { return lhs.rxor(rhs); }));
}

DataFrame DataFrame::rxor(const Shelf& other) const {
  return DataFrame(dataframe_map_shelves_(impl_ref_(), [&](const Shelf& col) { return col.rxor(other); }));
}

DataFrame DataFrame::compare(double other) const {
  return ne(other);
}

DataFrame DataFrame::compare(const DataFrame& other) const {
  return ne(other);
}

DataFrame DataFrame::compare(const DataFrame& other, const AlignOptions& options) const {
  return ne(other, options);
}

DataFrame DataFrame::compare(const Shelf& other, Axis axis) const {
  return ne(other, axis);
}

DataFrame DataFrame::compare(const Shelf& other, Axis axis, const AlignOptions& options) const {
  return ne(other, axis, options);
}

DataFrame DataFrame::compare(const Shelf& other, const AlignOptions& options, Axis axis) const {
  return ne(other, axis, options);
}

DataFrame operator+(const DataFrame& lhs, double rhs) { return lhs.add(rhs); }
DataFrame operator+(double lhs, const DataFrame& rhs) { return rhs.radd(lhs); }
DataFrame operator+(const DataFrame& lhs, const DataFrame& rhs) { return lhs.add(rhs); }
DataFrame operator+(const DataFrame& lhs, const Shelf& rhs) { return lhs.add(rhs); }
DataFrame operator+(const Shelf& lhs, const DataFrame& rhs) { return rhs.add(lhs); }

DataFrame operator-(const DataFrame& lhs, double rhs) { return lhs.sub(rhs); }
DataFrame operator-(double lhs, const DataFrame& rhs) { return rhs.rsub(lhs); }
DataFrame operator-(const DataFrame& lhs, const DataFrame& rhs) { return lhs.sub(rhs); }
DataFrame operator-(const DataFrame& lhs, const Shelf& rhs) { return lhs.sub(rhs); }
DataFrame operator-(const Shelf& lhs, const DataFrame& rhs) {
  return dataframe_math_shelf(rhs, lhs, Axis::Feature, BinaryMathOp::Sub, true);
}

DataFrame operator*(const DataFrame& lhs, double rhs) { return lhs.mul(rhs); }
DataFrame operator*(double lhs, const DataFrame& rhs) { return rhs.rmul(lhs); }
DataFrame operator*(const DataFrame& lhs, const DataFrame& rhs) { return lhs.mul(rhs); }
DataFrame operator*(const DataFrame& lhs, const Shelf& rhs) { return lhs.mul(rhs); }
DataFrame operator*(const Shelf& lhs, const DataFrame& rhs) { return rhs.mul(lhs); }

DataFrame operator/(const DataFrame& lhs, double rhs) { return lhs.truediv(rhs); }
DataFrame operator/(double lhs, const DataFrame& rhs) { return rhs.rtruediv(lhs); }
DataFrame operator/(const DataFrame& lhs, const DataFrame& rhs) { return lhs.truediv(rhs); }
DataFrame operator/(const DataFrame& lhs, const Shelf& rhs) { return lhs.truediv(rhs); }
DataFrame operator/(const Shelf& lhs, const DataFrame& rhs) {
  return dataframe_math_shelf(rhs, lhs, Axis::Feature, BinaryMathOp::TrueDiv, true);
}

DataFrame operator%(const DataFrame& lhs, double rhs) { return lhs.mod(rhs); }
DataFrame operator%(double lhs, const DataFrame& rhs) { return rhs.rmod(lhs); }
DataFrame operator%(const DataFrame& lhs, const DataFrame& rhs) { return lhs.mod(rhs); }
DataFrame operator%(const DataFrame& lhs, const Shelf& rhs) { return lhs.mod(rhs); }
DataFrame operator%(const Shelf& lhs, const DataFrame& rhs) {
  return dataframe_math_shelf(rhs, lhs, Axis::Feature, BinaryMathOp::Mod, true);
}

DataFrame operator==(const DataFrame& lhs, double rhs) { return lhs.eq(rhs); }
DataFrame operator==(double lhs, const DataFrame& rhs) { return rhs.eq(lhs); }
DataFrame operator==(const DataFrame& lhs, std::string_view rhs) { return lhs.eq(rhs); }
DataFrame operator==(std::string_view lhs, const DataFrame& rhs) { return rhs.eq(lhs); }
DataFrame operator==(const DataFrame& lhs, const char* rhs) {
  return lhs.eq(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator==(const char* lhs, const DataFrame& rhs) {
  return rhs.eq(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator==(const DataFrame& lhs, const DataFrame& rhs) { return lhs.eq(rhs); }
DataFrame operator==(const DataFrame& lhs, const Shelf& rhs) { return lhs.eq(rhs); }
DataFrame operator==(const Shelf& lhs, const DataFrame& rhs) { return rhs.eq(lhs); }

DataFrame operator!=(const DataFrame& lhs, double rhs) { return lhs.ne(rhs); }
DataFrame operator!=(double lhs, const DataFrame& rhs) { return rhs.ne(lhs); }
DataFrame operator!=(const DataFrame& lhs, std::string_view rhs) { return lhs.ne(rhs); }
DataFrame operator!=(std::string_view lhs, const DataFrame& rhs) { return rhs.ne(lhs); }
DataFrame operator!=(const DataFrame& lhs, const char* rhs) {
  return lhs.ne(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator!=(const char* lhs, const DataFrame& rhs) {
  return rhs.ne(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator!=(const DataFrame& lhs, const DataFrame& rhs) { return lhs.ne(rhs); }
DataFrame operator!=(const DataFrame& lhs, const Shelf& rhs) { return lhs.ne(rhs); }
DataFrame operator!=(const Shelf& lhs, const DataFrame& rhs) { return rhs.ne(lhs); }

DataFrame operator<(const DataFrame& lhs, double rhs) { return lhs.lt(rhs); }
DataFrame operator<(double lhs, const DataFrame& rhs) { return rhs.gt(lhs); }
DataFrame operator<(const DataFrame& lhs, std::string_view rhs) { return lhs.lt(rhs); }
DataFrame operator<(std::string_view lhs, const DataFrame& rhs) { return rhs.gt(lhs); }
DataFrame operator<(const DataFrame& lhs, const char* rhs) {
  return lhs.lt(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator<(const char* lhs, const DataFrame& rhs) {
  return rhs.gt(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator<(const DataFrame& lhs, const DataFrame& rhs) { return lhs.lt(rhs); }
DataFrame operator<(const DataFrame& lhs, const Shelf& rhs) { return lhs.lt(rhs); }
DataFrame operator<(const Shelf& lhs, const DataFrame& rhs) { return rhs.gt(lhs); }

DataFrame operator<=(const DataFrame& lhs, double rhs) { return lhs.le(rhs); }
DataFrame operator<=(double lhs, const DataFrame& rhs) { return rhs.ge(lhs); }
DataFrame operator<=(const DataFrame& lhs, std::string_view rhs) { return lhs.le(rhs); }
DataFrame operator<=(std::string_view lhs, const DataFrame& rhs) { return rhs.ge(lhs); }
DataFrame operator<=(const DataFrame& lhs, const char* rhs) {
  return lhs.le(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator<=(const char* lhs, const DataFrame& rhs) {
  return rhs.ge(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator<=(const DataFrame& lhs, const DataFrame& rhs) { return lhs.le(rhs); }
DataFrame operator<=(const DataFrame& lhs, const Shelf& rhs) { return lhs.le(rhs); }
DataFrame operator<=(const Shelf& lhs, const DataFrame& rhs) { return rhs.ge(lhs); }

DataFrame operator>(const DataFrame& lhs, double rhs) { return lhs.gt(rhs); }
DataFrame operator>(double lhs, const DataFrame& rhs) { return rhs.lt(lhs); }
DataFrame operator>(const DataFrame& lhs, std::string_view rhs) { return lhs.gt(rhs); }
DataFrame operator>(std::string_view lhs, const DataFrame& rhs) { return rhs.lt(lhs); }
DataFrame operator>(const DataFrame& lhs, const char* rhs) {
  return lhs.gt(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator>(const char* lhs, const DataFrame& rhs) {
  return rhs.lt(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator>(const DataFrame& lhs, const DataFrame& rhs) { return lhs.gt(rhs); }
DataFrame operator>(const DataFrame& lhs, const Shelf& rhs) { return lhs.gt(rhs); }
DataFrame operator>(const Shelf& lhs, const DataFrame& rhs) { return rhs.lt(lhs); }

DataFrame operator>=(const DataFrame& lhs, double rhs) { return lhs.ge(rhs); }
DataFrame operator>=(double lhs, const DataFrame& rhs) { return rhs.le(lhs); }
DataFrame operator>=(const DataFrame& lhs, std::string_view rhs) { return lhs.ge(rhs); }
DataFrame operator>=(std::string_view lhs, const DataFrame& rhs) { return rhs.le(lhs); }
DataFrame operator>=(const DataFrame& lhs, const char* rhs) {
  return lhs.ge(std::string_view{rhs != nullptr ? rhs : ""});
}
DataFrame operator>=(const char* lhs, const DataFrame& rhs) {
  return rhs.le(std::string_view{lhs != nullptr ? lhs : ""});
}
DataFrame operator>=(const DataFrame& lhs, const DataFrame& rhs) { return lhs.ge(rhs); }
DataFrame operator>=(const DataFrame& lhs, const Shelf& rhs) { return lhs.ge(rhs); }
DataFrame operator>=(const Shelf& lhs, const DataFrame& rhs) { return rhs.le(lhs); }

namespace {

template <class Compatible, class Apply>
std::optional<std::vector<Shelf>> dataframe_replace_selected_impl(
    const detail::DataFrameImpl& src,
    pluss::msharp::RangeView::Of<std::string_view> features,
    Compatible&& compatible,
    Apply&& apply,
    std::string_view where) {
  std::unordered_set<std::size_t> target_indices;

  if (features.size() == 0) {
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      if (compatible(src.columns_[i])) {
        target_indices.insert(i);
      }
    }
  } else {
    for (const auto& name : normalize_name_list(features)) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), std::string(where) + ": unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      target_indices.insert(it->second);
    }
  }

  if (target_indices.empty()) {
    return std::nullopt;
  }

  auto out_cols = src.columns_;
  bool changed = false;
  for (const auto idx : target_indices) {
    if (!compatible(out_cols[idx])) {
      continue;
    }
    out_cols[idx] = apply(out_cols[idx]);
    changed = true;
  }

  if (!changed) {
    return std::nullopt;
  }

  return out_cols;
}

} // namespace

DataFrame DataFrame::replace(double from, double to, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Series; },
      [from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(double, double)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(double from, pluss::null_t to, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Series; },
      [from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(double, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(pluss::null_t from, double to, pluss::msharp::RangeView::Of<std::string_view> features) const {
  return fillnull(to, features);
}

DataFrame DataFrame::replace(
    std::string_view from,
    std::string_view to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  const auto from_note = pluss::make_note(from);
  const auto to_note = pluss::make_note(to);
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Note; },
      [&from_note, &to_note](const Shelf& col) { return col.replace(from_note, to_note); },
      "DataFrame::replace(string, string)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    std::string_view from,
    pluss::null_t to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  const auto from_note = pluss::make_note(from);
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Note; },
      [&from_note, to](const Shelf& col) { return col.replace(from_note, to); },
      "DataFrame::replace(string, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    pluss::null_t from,
    std::string_view to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  return fillnull(to, features);
}

DataFrame DataFrame::replace(
    const pluss::Series& from,
    const pluss::Series& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Series; },
      [&from, &to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Series, Series)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Series& from,
    pluss::null_t to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Series; },
      [&from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Series, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    pluss::null_t from,
    const pluss::Series& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Series; },
      [&to, from](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(null, Series)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Note& from,
    const pluss::Note& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Note; },
      [&from, &to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Note, Note)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Note& from,
    pluss::null_t to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Note; },
      [&from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Note, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    pluss::null_t from,
    const pluss::Note& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Note; },
      [&to, from](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(null, Note)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Timeline& from,
    const pluss::Timeline& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) {
        return col.kind() == ShelfKind::Timeline;
      },
      [&from, &to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Timeline, Timeline)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Timeline& from,
    pluss::null_t to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) {
        return col.kind() == ShelfKind::Timeline;
      },
      [&from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Timeline, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    pluss::null_t from,
    const pluss::Timeline& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  return fillnull(to, features);
}

DataFrame DataFrame::replace(
    const pluss::Duration& from,
    const pluss::Duration& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Duration; },
      [&from, &to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Duration, Duration)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    const pluss::Duration& from,
    pluss::null_t to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  auto out_cols = dataframe_replace_selected_impl(
      src,
      features,
      [](const Shelf& col) { return col.kind() == ShelfKind::Duration; },
      [&from, to](const Shelf& col) { return col.replace(from, to); },
      "DataFrame::replace(Duration, null)");
  if (!out_cols.has_value()) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(*out_cols), src.cases_, src.title_));
}

DataFrame DataFrame::replace(
    pluss::null_t,
    const pluss::Duration& to,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  return fillnull(to, features);
}

namespace {

std::int64_t normalize_reduce_axis_(Axis axis, std::string_view where) {
  switch (axis) {
    case Axis::Feature:
      return 1;
    case Axis::Case:
      return 0;
  }
  PLUSS_FAIL(std::string(where) + ": axis must be Axis::Feature or Axis::Case");
}

struct ReduceMatrix_ {
  pluss::Series values = pluss::series::undefined();
  pluss::Series valid = pluss::series::undefined();
  std::vector<std::string> names;
  std::int64_t ncases{0};
};

std::vector<std::size_t> resolve_numeric_reduce_indices_(
    const detail::DataFrameImpl& src,
    std::string_view where) {
  std::vector<std::size_t> indices;
  indices.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    const auto& col = src.columns_[i];
    if (col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series())) {
      indices.push_back(i);
    }
  }
  PLUSS_CHECK(!indices.empty(), std::string(where) + ": no numeric features");
  return indices;
}

std::vector<std::size_t> resolve_bool_reduce_indices_(
    const detail::DataFrameImpl& src,
    pluss::msharp::RangeView::Of<std::string_view> features,
    std::string_view where) {
  std::vector<std::size_t> indices;
  if (features.size() == 0) {
    indices.reserve(src.columns_.size());
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      indices.push_back(i);
    }
  } else {
    std::unordered_set<std::string> seen;
    seen.reserve(features.size());
    indices.reserve(features.size());
    for (const auto key_sv : features) {
      const auto key = owned_name(key_sv);
      PLUSS_CHECK(!key.empty(), std::string(where) + ": feature name cannot be empty");
      PLUSS_CHECK(seen.insert(key).second, std::string(where) + ": duplicate feature '" + key + "'");
      const auto it = src.name_to_idx_.find(key);
      PLUSS_CHECK(it != src.name_to_idx_.end(), std::string(where) + ": unknown feature '" + key + "'", key, pluss::exception::map_keys(src.name_to_idx_));
      indices.push_back(it->second);
    }
  }

  PLUSS_CHECK(!indices.empty(), std::string(where) + ": no features selected");
  for (const auto idx : indices) {
    const auto& col = src.columns_[idx];
    PLUSS_CHECK(col.kind() == ShelfKind::Series,
                std::string(where) + ": feature '" + src.names_[idx] + "' must be a Bool Series");
    PLUSS_CHECK(col.as_series().scalar_type() == pluss::codem::ScalarType::Bool,
                std::string(where) + ": feature '" + src.names_[idx] + "' must be a Bool Series");
  }
  return indices;
}

std::vector<std::string> reduce_names_(
    const detail::DataFrameImpl& src,
    std::span<const std::size_t> indices) {
  std::vector<std::string> names;
  names.reserve(indices.size());
  std::transform(indices.begin(), indices.end(), std::back_inserter(names),
                 [&](const auto idx) { return src.names_[idx]; });
  return names;
}

pluss::Series validity_matrix_(
    const detail::DataFrameImpl& src,
    std::span<const std::size_t> indices,
    std::string_view where) {
  std::vector<pluss::Series> masks;
  masks.reserve(indices.size());
  std::transform(indices.begin(), indices.end(), std::back_inserter(masks), [&](const auto idx) {
    const auto& col = src.columns_[idx];
    return col.notnull().as_series().reshape({src.nrows_});
  });
  return pack_series_columns(masks, where, true);
}

ReduceMatrix_ numeric_reduce_matrix_(
    const detail::DataFrameImpl& src,
    std::string_view where) {
  const auto indices = resolve_numeric_reduce_indices_(src, where);
  const auto platform = src.columns_[indices.front()].as_series().platform();
  const auto compute_type =
      platform == pluss::codem::Platform::CPU
          ? pluss::codem::ScalarType::Float64
          : pluss::codem::ScalarType::Float32;
  std::vector<pluss::Series> columns;
  columns.reserve(indices.size());
  std::transform(indices.begin(), indices.end(), std::back_inserter(columns), [&](const auto idx) {
    PLUSS_CHECK(src.columns_[idx].as_series().platform() == platform,
                std::string(where) + ": numeric features must share a platform");
    return src.columns_[idx].as_series().reshape({src.nrows_}).to(compute_type);
  });
  return ReduceMatrix_{
      pack_series_columns(columns, where, true),
      validity_matrix_(src, indices, where),
      reduce_names_(src, indices),
      src.nrows_,
  };
}

ReduceMatrix_ bool_reduce_matrix_(
    const detail::DataFrameImpl& src,
    pluss::msharp::RangeView::Of<std::string_view> features,
    std::string_view where) {
  const auto indices = resolve_bool_reduce_indices_(src, features, where);
  std::vector<pluss::Series> columns;
  columns.reserve(indices.size());
  std::transform(indices.begin(), indices.end(), std::back_inserter(columns), [&](const auto idx) {
    return src.columns_[idx].as_series().reshape({src.nrows_});
  });
  return ReduceMatrix_{
      pack_series_columns(columns, where, true),
      validity_matrix_(src, indices, where),
      reduce_names_(src, indices),
      src.nrows_,
  };
}

Shelf with_reduce_labels_(
    Shelf out,
    const detail::DataFrameImpl& src,
  const std::vector<std::string>& names,
  std::int64_t axis) {
  if (axis == 0) {
    return detail::with_label_kind(out.label().set(make_note_shelf(names)), LabelKind::Feature);
  }
  return detail::with_label_kind(out.label().set(src.cases_), LabelKind::Case);
}

pluss::Series reduced_validity_(
    const ReduceMatrix_& matrix,
    std::int64_t axis,
    bool skipnull,
    bool identity_defined_for_empty) {
  const auto counts = matrix.valid.to(pluss::codem::ScalarType::Int64).sum(axis);
  if (!skipnull) {
    const auto reduced_size =
        axis == 0 ? matrix.ncases : static_cast<std::int64_t>(matrix.names.size());
    return counts.eq(static_cast<double>(reduced_size));
  }
  if (identity_defined_for_empty) {
    return pluss::series::ones(counts.sizes(), pluss::codem::ScalarType::Bool);
  }
  return counts.gt(0.0);
}

enum class NumericAxisOp_ : std::uint8_t {
  Sum,
  Min,
  Max,
  Mean,
  Median,
  Mad,
  Std,
  Var,
  Prod,
};

// One feature reduced where its cells are, in one or two passes over them: the value and the number of observed cells. For a CPU
// column of doubles, floats, or 64- or 32-bit integers; nothing for any other column, or for a median of a column that holds a NaN
// (the general route answers those). A NaN cell makes a sum, a mean, a minimum, a maximum, a spread NaN.
struct FeatureReduction_ {
  double value{0.0};
  std::int64_t count{0};
};

std::optional<FeatureReduction_> reduce_feature_in_place_(const Shelf& col, NumericAxisOp_ op) {
  if (col.kind() != ShelfKind::Series) return std::nullopt;
  const auto series = col.as_series();
  if (!series.is_cpu() || !series.is_contiguous()) return std::nullopt;
  const bool* ok = nullptr;
  pluss::Series valid = pluss::series::undefined();
  if (detail::has_mask(col)) {
    valid = detail::validity_mask(col)->contiguous();
    if (!valid.is_cpu()) return std::nullopt;
    ok = reinterpret_cast<const bool*>(valid.raw_data());
  }
  const auto n = series.numel();
  const auto run = [&](auto sample) -> std::optional<FeatureReduction_> {
    using T = decltype(sample);
    const auto* v = reinterpret_cast<const T*>(series.raw_data());
    FeatureReduction_ out;
    const auto each = [&](auto&& body) {
      for (std::int64_t i = 0; i < n; ++i) {
        if (ok == nullptr || ok[i]) body(static_cast<double>(v[i]));
      }
    };
    switch (op) {
      case NumericAxisOp_::Sum:
      case NumericAxisOp_::Mean:
      case NumericAxisOp_::Std:
      case NumericAxisOp_::Var: {
        // The sum is taken in blocks, so a long column does not lose its small terms against a large running total.
        constexpr std::int64_t block = 1024;
        double total = 0.0;
        // Each block is added with no branch per cell (a missing cell adds 0 and counts 0), so the loop runs in vector registers.
        for (std::int64_t begin = 0; begin < n; begin += block) {
          const auto end = std::min(n, begin + block);
          // Four running totals, so the additions do not wait on one another.
          double p0 = 0.0, p1 = 0.0, p2 = 0.0, p3 = 0.0;
          std::int64_t seen = 0;
          std::int64_t i = begin;
          if (ok == nullptr) {
            for (; i + 4 <= end; i += 4) {
              p0 += static_cast<double>(v[i]);
              p1 += static_cast<double>(v[i + 1]);
              p2 += static_cast<double>(v[i + 2]);
              p3 += static_cast<double>(v[i + 3]);
            }
            for (; i < end; ++i) p0 += static_cast<double>(v[i]);
            seen = end - begin;
          } else {
            for (; i + 4 <= end; i += 4) {
              p0 += ok[i] ? static_cast<double>(v[i]) : 0.0;
              p1 += ok[i + 1] ? static_cast<double>(v[i + 1]) : 0.0;
              p2 += ok[i + 2] ? static_cast<double>(v[i + 2]) : 0.0;
              p3 += ok[i + 3] ? static_cast<double>(v[i + 3]) : 0.0;
              seen += ok[i] + ok[i + 1] + ok[i + 2] + ok[i + 3];
            }
            for (; i < end; ++i) {
              p0 += ok[i] ? static_cast<double>(v[i]) : 0.0;
              seen += ok[i];
            }
          }
          const double partial = (p0 + p1) + (p2 + p3);
          total += partial;
          out.count += seen;
        }
        std::int64_t in_block = 0;
        if (op == NumericAxisOp_::Sum) {
          out.value = total;
          return out;
        }
        const double mean = total / static_cast<double>(out.count);
        if (op == NumericAxisOp_::Mean) {
          out.value = mean;
          return out;
        }
        double squares = 0.0;
        double square_partial = 0.0;
        in_block = 0;
        each([&](double x) {
          const double d = x - mean;
          square_partial += d * d;
          if (++in_block == block) {
            squares += square_partial;
            square_partial = 0.0;
            in_block = 0;
          }
        });
        squares += square_partial;
        out.value = squares / (static_cast<double>(out.count) - 1.0);
        if (op == NumericAxisOp_::Std) out.value = std::sqrt(out.value);
        return out;
      }
      case NumericAxisOp_::Prod: {
        double product = 1.0;
        each([&](double x) { product *= x; ++out.count; });
        out.value = product;
        return out;
      }
      case NumericAxisOp_::Min:
      case NumericAxisOp_::Max: {
        const bool want_min = op == NumericAxisOp_::Min;
        double best = 0.0;
        each([&](double x) {
          if (out.count++ == 0) {
            best = x;
          } else if (best == best && (x != x || (want_min ? x < best : x > best))) {
            best = x;
          }
        });
        out.value = out.count == 0 ? (want_min ? std::numeric_limits<double>::infinity() : -std::numeric_limits<double>::infinity()) : best;
        return out;
      }
      case NumericAxisOp_::Mad: return std::nullopt;
      case NumericAxisOp_::Median: {
        std::vector<double> kept;
        kept.reserve(static_cast<std::size_t>(n));
        bool clean = true;
        each([&](double x) {
          if (x != x) clean = false;
          kept.push_back(x);
        });
        if (!clean) return std::nullopt;
        out.count = static_cast<std::int64_t>(kept.size());
        if (kept.empty()) {
          out.value = std::numeric_limits<double>::quiet_NaN();
          return out;
        }
        const auto upper = static_cast<std::size_t>(out.count / 2);
        std::nth_element(kept.begin(), kept.begin() + static_cast<std::ptrdiff_t>(upper), kept.end());
        double median = kept[upper];
        if (out.count % 2 == 0) {
          const double lower = *std::max_element(kept.begin(), kept.begin() + static_cast<std::ptrdiff_t>(upper));
          median = lower + (median - lower) * 0.5;
        }
        out.value = median;
        return out;
      }
    }
    return std::nullopt;
  };
  switch (series.scalar_type()) {
    case pluss::codem::ScalarType::Float64: return run(double{});
    case pluss::codem::ScalarType::Float32: return run(float{});
    case pluss::codem::ScalarType::Int64: return run(std::int64_t{});
    case pluss::codem::ScalarType::Int32: return run(std::int32_t{});
    default: return std::nullopt;
  }
}

// Per-feature reduction (axis 0) without packing the features into one matrix: each feature is reduced as it is, so the
// values are not copied into a 2-D matrix, and a feature with no missing cells is not masked at all.
// Nothing when the median of some feature has to go through the packed matrix.
std::optional<Shelf> reduce_numeric_by_feature_(
    const detail::DataFrameImpl& src,
    bool skipnull,
    NumericAxisOp_ op,
    std::string_view where) {
  const auto indices = resolve_numeric_reduce_indices_(src, where);
  const auto platform = src.columns_[indices.front()].as_series().platform();
  const auto compute_type =
      platform == pluss::codem::Platform::CPU ? pluss::codem::ScalarType::Float64 : pluss::codem::ScalarType::Float32;
  const bool identity_defined = op == NumericAxisOp_::Sum || op == NumericAxisOp_::Prod;
  const auto to_one = [](const pluss::Series& scalar) { return scalar.reshape({1}); };
  std::vector<pluss::Series> value_cells, count_cells;
  value_cells.reserve(indices.size());
  count_cells.reserve(indices.size());
  // A feature on the CPU is reduced where its cells are (reduce_feature_in_place_), the features side by side when that pays.
  std::vector<std::optional<FeatureReduction_>> in_place(indices.size());
  if (platform == pluss::codem::Platform::CPU) {
    const auto count = static_cast<std::int64_t>(indices.size());
    pluss::mic::for_each_piece(count, count * src.nrows_, src.nrows_, [&](std::int64_t i) {
      in_place[static_cast<std::size_t>(i)] = reduce_feature_in_place_(src.columns_[indices[static_cast<std::size_t>(i)]], op);
    });
  }
  for (std::size_t position = 0; position < indices.size(); ++position) {
    const auto idx = indices[position];
    const auto& col = src.columns_[idx];
    PLUSS_CHECK(col.as_series().platform() == platform, std::string(where) + ": numeric features must share a platform");
    if (in_place[position].has_value()) {
      auto cell = pluss::series::empty({1}, pluss::codem::ScalarType::Float64);
      *reinterpret_cast<double*>(cell.raw_data()) = in_place[position]->value;
      auto counted = pluss::series::empty({1}, pluss::codem::ScalarType::Int64);
      *reinterpret_cast<std::int64_t*>(counted.raw_data()) = in_place[position]->count;
      value_cells.push_back(cell);
      count_cells.push_back(counted);
      continue;
    }
    if (op == NumericAxisOp_::Median || op == NumericAxisOp_::Mad) {
      return std::nullopt;
    }
    const auto values = col.as_series().reshape({src.nrows_}).to(compute_type);
    const bool masked = detail::has_mask(col);
    const auto valid = masked ? col.notnull().as_series().reshape({src.nrows_}) : pluss::Series{};
    const auto count = masked ? valid.to(pluss::codem::ScalarType::Int64).sum()
                              : pluss::series::full({1}, static_cast<double>(src.nrows_), pluss::codem::ScalarType::Int64).to(platform);
    const auto fill = [&](const pluss::Series& x, double neutral) { return masked ? x.where(valid, neutral) : x; };
    pluss::Series value = pluss::series::undefined();
    switch (op) {
      case NumericAxisOp_::Sum: value = fill(values, 0.0).sum(); break;
      case NumericAxisOp_::Prod: value = fill(values, 1.0).prod(); break;
      case NumericAxisOp_::Min: value = fill(values, std::numeric_limits<double>::infinity()).min(0); break;
      case NumericAxisOp_::Max: value = fill(values, -std::numeric_limits<double>::infinity()).max(0); break;
      case NumericAxisOp_::Mean: value = fill(values, 0.0).sum() / count.to(pluss::codem::ScalarType::Float64); break;
      case NumericAxisOp_::Std:
      case NumericAxisOp_::Var: {
        const auto n_valid = count.to(pluss::codem::ScalarType::Float64);
        const auto mean = fill(values, 0.0).sum() / n_valid;
        const auto centered = values - mean;
        value = fill(centered * centered, 0.0).sum() / (n_valid - 1.0);
        if (op == NumericAxisOp_::Std) {
          value = value.sqrt();
        }
        break;
      }
      case NumericAxisOp_::Median:
      case NumericAxisOp_::Mad: PLUSS_FAIL(std::string(where) + ": the median and the mad are reduced through the packed matrix");
    }
    value_cells.push_back(to_one(value));
    count_cells.push_back(to_one(count));
  }
  const auto k = static_cast<std::int64_t>(indices.size());
  const auto values = pack_series_columns(value_cells, where, true).reshape({k});
  const auto counts = pack_series_columns(count_cells, where, true).reshape({k});
  pluss::Series valid = pluss::series::undefined();
  if (!skipnull) {
    valid = counts.eq(static_cast<double>(src.nrows_));
  } else if (identity_defined) {
    valid = pluss::series::ones({k}, pluss::codem::ScalarType::Bool);
  } else {
    valid = counts.gt(0.0);
  }
  return with_reduce_labels_(Shelf(values, valid), src, reduce_names_(src, indices), /*axis=*/0);
}

Shelf reduce_numeric_(
    const detail::DataFrameImpl& src,
    std::int64_t axis,
    bool skipnull,
    NumericAxisOp_ op,
    std::string_view where) {
  if (axis == 0 && src.nrows_ > 0) {
    if (auto by_feature = reduce_numeric_by_feature_(src, skipnull, op, where)) {
      return *by_feature;
    }
  }
  const auto matrix = numeric_reduce_matrix_(src, where);
  const auto output_size =
      axis == 0 ? static_cast<std::int64_t>(matrix.names.size()) : matrix.ncases;
  const auto reduced_size =
      axis == 0 ? matrix.ncases : static_cast<std::int64_t>(matrix.names.size());
  const bool identity_defined =
      op == NumericAxisOp_::Sum || op == NumericAxisOp_::Prod;

  if (reduced_size == 0) {
    const auto fill = op == NumericAxisOp_::Sum
                          ? 0.0
                          : op == NumericAxisOp_::Prod
                                ? 1.0
                                : std::numeric_limits<double>::quiet_NaN();
    auto values = pluss::series::full(
        {output_size}, fill, pluss::codem::ScalarType::Float64);
    auto valid = identity_defined
                     ? pluss::series::ones({output_size}, pluss::codem::ScalarType::Bool)
                     : pluss::series::zeros({output_size}, pluss::codem::ScalarType::Bool);
    return with_reduce_labels_(Shelf(values, valid), src, matrix.names, axis);
  }

  const auto invalid = matrix.valid.logical_not();
  const auto counts = matrix.valid.to(pluss::codem::ScalarType::Int64).sum(axis);
  pluss::Series values = pluss::series::undefined();
  switch (op) {
    case NumericAxisOp_::Sum:
      values = pluss::series::where(invalid, 0.0, matrix.values).sum(axis);
      break;
    case NumericAxisOp_::Prod:
      values = pluss::series::where(invalid, 1.0, matrix.values).prod(axis);
      break;
    case NumericAxisOp_::Min:
      values = pluss::series::where(invalid, std::numeric_limits<double>::infinity(), matrix.values).min(axis);
      break;
    case NumericAxisOp_::Max:
      values = pluss::series::where(invalid, -std::numeric_limits<double>::infinity(), matrix.values).max(axis);
      break;
    case NumericAxisOp_::Mean:
      values = pluss::series::where(invalid, 0.0, matrix.values).sum(axis)
               / counts.to(pluss::codem::ScalarType::Float64);
      break;
    case NumericAxisOp_::Median:
    case NumericAxisOp_::Mad: {
      // The median of the valid cells along the axis; the invalid cells sort last and are never picked.
      const auto lower = (counts - 1.0).floor_divide(2.0).to(pluss::codem::ScalarType::Int64);
      const auto upper = counts.floor_divide(2.0).to(pluss::codem::ScalarType::Int64);
      const auto lower_index = axis == 0 ? lower.reshape({1, output_size}) : lower.reshape({output_size, 1});
      const auto upper_index = axis == 0 ? upper.reshape({1, output_size}) : upper.reshape({output_size, 1});
      const auto median_of = [&](const pluss::Series& cells) {
        const auto sorted =
            pluss::series::where(invalid, std::numeric_limits<double>::infinity(), cells).sort_pair(axis).first;
        const auto lower_values = sorted.gather(axis, lower_index).squeeze(axis);
        const auto upper_values = sorted.gather(axis, upper_index).squeeze(axis);
        return (lower_values + upper_values) * 0.5;
      };
      values = median_of(matrix.values);
      if (op == NumericAxisOp_::Mad) {
        // The median of the distances from the median.
        const auto centre = axis == 0 ? values.reshape({1, output_size}) : values.reshape({output_size, 1});
        values = median_of((matrix.values - centre).abs());
      }
      break;
    }
    case NumericAxisOp_::Std:
    case NumericAxisOp_::Var: {
      const auto count_values = counts.to(pluss::codem::ScalarType::Float64);
      const auto means = pluss::series::where(invalid, 0.0, matrix.values).sum(axis) / count_values;
      const auto means_2d =
          axis == 0
              ? means.reshape({1, static_cast<std::int64_t>(matrix.names.size())})
              : means.reshape({matrix.ncases, 1});
      const auto centered = matrix.values - means_2d;
      const auto sum_squares = pluss::series::where(invalid, 0.0, (centered * centered)).sum(axis);
      values = sum_squares / (count_values - 1.0);
      if (op == NumericAxisOp_::Std) {
        values = values.sqrt();
      }
      break;
    }
  }

  const auto valid = reduced_validity_(matrix, axis, skipnull, identity_defined);
  return with_reduce_labels_(Shelf(values, valid), src, matrix.names, axis);
}

Shelf reduce_bool_(
    const detail::DataFrameImpl& src,
    std::int64_t axis,
    pluss::msharp::RangeView::Of<std::string_view> features,
    bool use_all,
    bool skipnull,
    std::string_view where) {
  // Reducing over the cases of Bool columns on the CPU: each column is scanned where it is, stopping at the first cell that decides the
  // answer, with no matrix of the columns packed first (columns side by side when there are enough cells to pay for it).
  if (axis == 0) {
    const auto indices = resolve_bool_reduce_indices_(src, features, where);
    bool in_place = !indices.empty();
    for (const auto idx : indices) {
      const auto& col = src.columns_[idx];
      if (col.kind() != ShelfKind::Series || col.as_series().scalar_type() != pluss::codem::ScalarType::Bool || !col.as_series().is_cpu() ||
          !col.as_series().is_contiguous() || col.as_series().dim() != 1) {
        in_place = false;
        break;
      }
    }
    if (in_place) {
      const auto count = static_cast<std::int64_t>(indices.size());
      auto values = pluss::series::empty({count}, pluss::codem::ScalarType::Bool);
      auto all_valid = pluss::series::empty({count}, pluss::codem::ScalarType::Bool);
      auto* out = reinterpret_cast<bool*>(values.raw_data());
      auto* full = reinterpret_cast<bool*>(all_valid.raw_data());
      const auto scan = [&](std::int64_t k) {
        const auto& col = src.columns_[indices[static_cast<std::size_t>(k)]];
        const auto* cells = reinterpret_cast<const bool*>(col.as_series().raw_data());
        const auto n = col.as_series().numel();
        pluss::Series hold = pluss::series::undefined();
        const bool* ok = nullptr;
        if (detail::has_mask(col)) {
          hold = detail::validity_mask(col)->contiguous();
          ok = reinterpret_cast<const bool*>(hold.raw_data());
        }
        bool answer = use_all;
        for (std::int64_t i = 0; i < n; ++i) {
          const bool seen = ok == nullptr || ok[i];
          if (use_all ? (seen && !cells[i]) : (seen && cells[i])) {
            answer = !use_all;
            break;
          }
        }
        out[k] = answer;
        bool complete = true;
        if (ok != nullptr) {
          for (std::int64_t i = 0; i < n && complete; ++i) complete = ok[i];
        }
        full[k] = complete;
      };
      if (pluss::mic::fan_out_worth(count, count * src.nrows_, src.nrows_)) {
        pluss::tils::parfor(count, scan);
      } else {
        for (std::int64_t k = 0; k < count; ++k) scan(k);
      }
      const auto valid = skipnull ? pluss::series::ones({count}, pluss::codem::ScalarType::Bool) : all_valid;
      return with_reduce_labels_(Shelf(values, valid), src, reduce_names_(src, indices), axis);
    }
  }
  const auto matrix = bool_reduce_matrix_(src, features, where);
  const auto prepared =
      use_all ? matrix.values.logical_or(matrix.valid.logical_not())
              : matrix.values.logical_and(matrix.valid);
  const auto values = use_all ? prepared.all(axis) : prepared.any(axis);
  const auto valid =
      skipnull ? pluss::series::ones(values.sizes(), pluss::codem::ScalarType::Bool)
             : matrix.valid.all(axis);
  return with_reduce_labels_(Shelf(values, valid), src, matrix.names, axis);
}

bool has_any_numeric_feature_(const detail::DataFrameImpl& src) {
  for (const auto& col : src.columns_) {
    if (col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series())) {
      return true;
    }
  }
  return false;
}

std::vector<std::size_t> resolve_temporal_reduce_indices_(const detail::DataFrameImpl& src) {
  std::vector<std::size_t> indices;
  indices.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    const auto kind = src.columns_[i].kind();
    if (kind == ShelfKind::Timeline) {
      indices.push_back(i);
    }
  }
  return indices;
}

pluss::Timeline reduce_rebuild_timeline_like_(
    const pluss::Timeline& reference,
    const std::vector<std::int64_t>& ticks) {
  const std::array<std::int64_t, 1> shape{static_cast<std::int64_t>(ticks.size())};
  auto out = pluss::codeh::ops_internal::timeline_from_epoch_nanos(
      std::span<const std::int64_t>(ticks.data(), ticks.size()),
      std::span<const std::int64_t>(shape.data(), shape.size()));
  out.unsafe_tz_name() = std::string(reference.tz());
  return out;
}

// Per-feature min/max across Timeline columns (Axis::Case only -- each
// feature reduces to one timestamp, mirroring Shelf::min()/max() on a single
// temporal column). A column with no valid rows -- or any null when skipnull
// is false -- contributes a NULL entry instead.
Shelf reduce_temporal_minmax_(
    const detail::DataFrameImpl& src,
    std::span<const std::size_t> indices,
    bool want_max,
    bool skipnull,
    std::string_view where) {
  const auto reference_timeline = src.columns_[indices.front()].as_timeline();

  std::vector<std::int64_t> ticks(indices.size(), 0);
  std::vector<bool> valid(indices.size(), false);

  for (std::size_t k = 0; k < indices.size(); ++k) {
    const auto& col = src.columns_[indices[k]];
    const pluss::Timeline timeline = col.as_timeline();
    const auto all_ticks = timeline.ticks();

    bool any_invalid = false;
    std::vector<std::int64_t> observed;
    observed.reserve(all_ticks.size());
    for (std::int64_t i = 0; i < col.size(); ++i) {
      if (detail::valid_at(col, i)) {
        observed.push_back(all_ticks[static_cast<std::size_t>(i)]);
      } else {
        any_invalid = true;
      }
    }
    if (observed.empty() || (!skipnull && any_invalid)) {
      continue; // ticks[k] stays 0, valid[k] stays false -> NULL entry
    }
    ticks[k] = want_max ? *std::max_element(observed.begin(), observed.end())
                        : *std::min_element(observed.begin(), observed.end());
    valid[k] = true;
  }

  auto out_timeline = reduce_rebuild_timeline_like_(reference_timeline, ticks);
  auto validity = bool_series_from_keep(valid);
  Shelf values = Shelf(out_timeline, validity);
  return with_reduce_labels_(values, src, reduce_names_(src, indices), /*axis=*/0);
}

} // namespace

Shelf DataFrame::sum(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::sum");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Sum, "DataFrame::sum");
}

Shelf DataFrame::mean(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::mean");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Mean, "DataFrame::mean");
}

Shelf DataFrame::median(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::median");
  return reduce_numeric_(
      impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Median, "DataFrame::median");
}

Shelf DataFrame::mad(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::mad");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Mad, "DataFrame::mad");
}

Shelf DataFrame::min(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::min");
  const auto& src = impl_ref_();
  if (normalized_axis == 0 && !has_any_numeric_feature_(src)) {
    const auto temporal_indices = resolve_temporal_reduce_indices_(src);
    if (!temporal_indices.empty()) {
      return reduce_temporal_minmax_(src, temporal_indices, /*want_max=*/false, skipnull, "DataFrame::min");
    }
  }
  return reduce_numeric_(src, normalized_axis, skipnull, NumericAxisOp_::Min, "DataFrame::min");
}

Shelf DataFrame::max(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::max");
  const auto& src = impl_ref_();
  if (normalized_axis == 0 && !has_any_numeric_feature_(src)) {
    const auto temporal_indices = resolve_temporal_reduce_indices_(src);
    if (!temporal_indices.empty()) {
      return reduce_temporal_minmax_(src, temporal_indices, /*want_max=*/true, skipnull, "DataFrame::max");
    }
  }
  return reduce_numeric_(src, normalized_axis, skipnull, NumericAxisOp_::Max, "DataFrame::max");
}

Shelf DataFrame::std(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::std");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Std, "DataFrame::std");
}

Shelf DataFrame::var(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::var");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Var, "DataFrame::var");
}

Shelf DataFrame::prod(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::prod");
  return reduce_numeric_(impl_ref_(), normalized_axis, skipnull, NumericAxisOp_::Prod, "DataFrame::prod");
}

Shelf DataFrame::count(Axis axis) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::count");
  const auto& src = impl_ref_();
  PLUSS_CHECK(!src.columns_.empty(), "DataFrame::count: no features");
  std::vector<std::size_t> indices(src.columns_.size());
  std::iota(indices.begin(), indices.end(), std::size_t{0});
  const auto names = reduce_names_(src, indices);
  // Counting down the cases: each feature's observed cells are counted by the Shelf helper, with no matrix of flags packed first.
  if (normalized_axis == 0) {
    auto counts = pluss::series::empty({static_cast<std::int64_t>(src.columns_.size())}, pluss::codem::ScalarType::Int64);
    auto* out_counts = reinterpret_cast<std::int64_t*>(counts.raw_data());
    bool in_place = true;
    for (std::size_t i = 0; i < src.columns_.size() && in_place; ++i) {
      const auto observed = detail::observed_count_of(src.columns_[i]);
      in_place = observed.has_value();
      if (in_place) out_counts[i] = *observed;
    }
    if (in_place) return with_reduce_labels_(Shelf(counts), src, names, normalized_axis);
  }
  const auto valid = validity_matrix_(src, indices, "DataFrame::count");
  auto out = Shelf(valid.to(pluss::codem::ScalarType::Int64).sum(normalized_axis));
  return with_reduce_labels_(std::move(out), src, names, normalized_axis);
}

Shelf DataFrame::any(bool skipnull) const {
  return any(Axis::Case, {}, skipnull);
}

Shelf DataFrame::any(pluss::msharp::RangeView::Of<std::string_view> features, bool skipnull) const {
  return any(Axis::Case, features, skipnull);
}

Shelf DataFrame::any(Axis axis, bool skipnull) const {
  return any(axis, {}, skipnull);
}

Shelf DataFrame::any(Axis axis,
                      pluss::msharp::RangeView::Of<std::string_view> features,
                      bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::any");
  return reduce_bool_(
      impl_ref_(), normalized_axis, features, false, skipnull, "DataFrame::any");
}

Shelf DataFrame::all(bool skipnull) const {
  return all(Axis::Case, {}, skipnull);
}

Shelf DataFrame::all(pluss::msharp::RangeView::Of<std::string_view> features, bool skipnull) const {
  return all(Axis::Case, features, skipnull);
}

Shelf DataFrame::all(Axis axis, bool skipnull) const {
  return all(axis, {}, skipnull);
}

Shelf DataFrame::all(Axis axis,
                      pluss::msharp::RangeView::Of<std::string_view> features,
                      bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::all");
  return reduce_bool_(
      impl_ref_(), normalized_axis, features, true, skipnull, "DataFrame::all");
}

Shelf DataFrame::csmin(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::csmin");
  const auto& src = impl_ref_();
  // Down the cases, each numeric feature is scanned where it is for the row of its extreme cell, with no matrix packed first.
  if (normalized_axis == 0) {
    const auto picked = resolve_numeric_reduce_indices_(src, "DataFrame::csmin");
    std::vector<std::int64_t> rows(picked.size());
    std::vector<bool> kept(picked.size(), true);
    bool in_place = src.nrows_ > 0;
    for (std::size_t k = 0; k < picked.size() && in_place; ++k) {
      const auto found = detail::arg_extreme_of(src.columns_[picked[k]], true);
      if (!found) {
        in_place = false;
        break;
      }
      rows[k] = found->row;
      kept[k] = skipnull ? found->observed > 0 : found->observed == src.nrows_;
    }
    if (in_place) {
      auto out = src.cases_.take(rows).with_mask(bool_series_from_keep(kept));
      return with_reduce_labels_(std::move(out), src, reduce_names_(src, picked), normalized_axis);
    }
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::csmin");
  const auto reduced_size =
      normalized_axis == 0 ? matrix.ncases : static_cast<std::int64_t>(matrix.names.size());
  PLUSS_CHECK(reduced_size > 0, "DataFrame::csmin: cannot reduce an empty axis");
  const auto indices = pluss::series::where(matrix.valid.logical_not(), std::numeric_limits<double>::infinity(), matrix.values)
                           .argmin(normalized_axis)
                           .host<std::int64_t>();
  auto out = normalized_axis == 0
                 ? src.cases_.take(indices)
                 : make_note_shelf(matrix.names).take(indices);
  out = out.with_mask(
      reduced_validity_(matrix, normalized_axis, skipnull, false));
  return with_reduce_labels_(std::move(out), src, matrix.names, normalized_axis);
}

Shelf DataFrame::csmax(Axis axis, bool skipnull) const {
  const auto normalized_axis = normalize_reduce_axis_(axis, "DataFrame::csmax");
  const auto& src = impl_ref_();
  // Down the cases, each numeric feature is scanned where it is for the row of its extreme cell, with no matrix packed first.
  if (normalized_axis == 0) {
    const auto picked = resolve_numeric_reduce_indices_(src, "DataFrame::csmax");
    std::vector<std::int64_t> rows(picked.size());
    std::vector<bool> kept(picked.size(), true);
    bool in_place = src.nrows_ > 0;
    for (std::size_t k = 0; k < picked.size() && in_place; ++k) {
      const auto found = detail::arg_extreme_of(src.columns_[picked[k]], false);
      if (!found) {
        in_place = false;
        break;
      }
      rows[k] = found->row;
      kept[k] = skipnull ? found->observed > 0 : found->observed == src.nrows_;
    }
    if (in_place) {
      auto out = src.cases_.take(rows).with_mask(bool_series_from_keep(kept));
      return with_reduce_labels_(std::move(out), src, reduce_names_(src, picked), normalized_axis);
    }
  }
  const auto matrix = numeric_reduce_matrix_(src, "DataFrame::csmax");
  const auto reduced_size =
      normalized_axis == 0 ? matrix.ncases : static_cast<std::int64_t>(matrix.names.size());
  PLUSS_CHECK(reduced_size > 0, "DataFrame::csmax: cannot reduce an empty axis");
  const auto indices = pluss::series::where(matrix.valid.logical_not(), -std::numeric_limits<double>::infinity(), matrix.values)
                           .argmax(normalized_axis)
                           .host<std::int64_t>();
  auto out = normalized_axis == 0
                 ? src.cases_.take(indices)
                 : make_note_shelf(matrix.names).take(indices);
  out = out.with_mask(
      reduced_validity_(matrix, normalized_axis, skipnull, false));
  return with_reduce_labels_(std::move(out), src, matrix.names, normalized_axis);
}

Shelf DataFrame::ndistinct(bool dropnull) const {
  return ndistinct({}, dropnull);
}

Shelf DataFrame::ndistinct(pluss::msharp::RangeView::Of<std::string_view> features,
                            bool dropnull) const {
  const auto& src = impl_ref_();

  std::vector<std::string> names;
  if (features.size() == 0) {
    names = src.names_;
  } else {
    std::unordered_set<std::string> seen;
    seen.reserve(features.size());
    names.reserve(features.size());
    for (const auto feature : features) {
      const auto key = owned_name(feature);
      PLUSS_CHECK(!key.empty(), "DataFrame::ndistinct: feature name cannot be empty");
      if (!seen.insert(key).second) {
        continue;
      }
      const auto it = src.name_to_idx_.find(key);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::ndistinct: unknown feature '" + key + "'", key, pluss::exception::map_keys(src.name_to_idx_));
      names.push_back(key);
    }
  }

  PLUSS_CHECK(!names.empty(), "DataFrame::ndistinct: no features");

  std::vector<std::int64_t> values;
  values.reserve(names.size());
  for (const auto& name : names) {
    const auto it = src.name_to_idx_.find(name);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::ndistinct: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
    values.push_back(src.columns_[it->second].ndistinct(dropnull).as_series().host<std::int64_t>().front());
  }

  return make_i64_shelf(values)
      .label().set(make_note_shelf(names))
      .name("ndistinct");
}

Shelf DataFrame::freq() const {
  return freq(FreqOptions{});
}

Shelf DataFrame::freq(FreqOptions options) const {
  PLUSS_CHECK(options.top >= 0, "DataFrame::freq: top must be >= 0");
  PLUSS_CHECK(nfeatures() > 0, "DataFrame::freq: no features");

  const auto& names = features();
  std::vector<std::string_view> key_views;
  key_views.reserve(names.size());
  for (const auto& name : names) {
    key_views.push_back(name);
  }

  auto grouped = group(
      pluss::msharp::RangeView::Of<std::string_view>(
          std::span<const std::string_view>(key_views.data(), key_views.size())),
      {GroupSpec{"count", "", GroupOp::Count}},
      options.dropnull,
      false);

  if (options.sort) {
    grouped = grouped.arrange({ArrangeSpec{"count", options.ascending, true}});
  }
  if (options.top > 0) {
    grouped = grouped.slice(0, std::min<std::int64_t>(grouped.ncases(), options.top));
  }

  grouped = grouped.labels().set(
      pluss::msharp::RangeView::Of<std::string_view>(
          std::span<const std::string_view>(key_views.data(), key_views.size())),
      true,
      "\x1F");

  auto labels = grouped.labels().values().name(freq_label_name_token_(names));
  auto out = grouped.features("count").label().set(labels);
  if (options.kind == FreqKind::Prop) {
    if (out.size() == 0) {
      out = make_f64_shelf({}).label().set(labels);
    } else {
      const auto total = out.sum().shelf().as_series().host<double>().front();
      out = out.div(total).label().set(labels);
    }
    return out.name("prop");
  }
  return out.name("count");
}

Shelf DataFrame::duplicated(bool keep_first,
                             bool keep_last) const {
  return duplicated({}, keep_first, keep_last);
}

Shelf DataFrame::duplicated(pluss::msharp::RangeView::Of<std::string_view> features,
                             bool keep_first,
                             bool keep_last) const {
  PLUSS_CHECK(!(keep_first && keep_last),
              "DataFrame::duplicated: keep_first and keep_last cannot both be true");
  const auto scoped = features.empty() ? *this : this->features(features);
  if (scoped.nfeatures() == 1) {
    const auto name = scoped.features().front();
    return scoped.features(name)
        .duplicated(keep_first, keep_last)
        .label().set(scoped.labels().values())
        .name("duplicated");
  }

  std::vector<Shelf> key_columns;
  for (const auto& name : scoped.features()) key_columns.push_back(scoped.features(name));
  if (const auto grouped = detail::row_groups_of(key_columns, scoped.ncases())) {
    const auto n = scoped.ncases();
    std::vector<std::int64_t> count(grouped->first_rows.size(), 0);
    for (const auto code : grouped->code) ++count[static_cast<std::size_t>(code)];
    auto out = pluss::series::empty({n}, pluss::codem::ScalarType::Bool);
    auto* flag = reinterpret_cast<bool*>(out.raw_data());
    std::vector<std::int64_t> seen(count.size(), 0);
    for (std::int64_t row = 0; row < n; ++row) {
      const auto g = static_cast<std::size_t>(grouped->code[static_cast<std::size_t>(row)]);
      const auto at = seen[g]++;
      flag[row] = count[g] > 1 && at >= (keep_first ? 1 : 0) && at < count[g] - (keep_last ? 1 : 0);
    }
    return Shelf(out).label().set(scoped.labels().values()).name("duplicated");
  }
  std::unordered_map<std::string, std::vector<std::int64_t>> rows_by_key;
  rows_by_key.reserve(static_cast<std::size_t>(scoped.ncases()));
  for (std::int64_t row = 0; row < scoped.ncases(); ++row) {
    std::string key;
    for (const auto& column : key_columns) {
      if (!key.empty()) key += "|";
      key += detail::valid_at(column, row) ? shelf_key_at(column, row) : "NULL";
    }
    rows_by_key[key].push_back(row);
  }
  std::vector<bool> mask(static_cast<std::size_t>(scoped.ncases()), false);
  for (const auto& [_, rows] : rows_by_key) {
    if (rows.size() <= 1) continue;
    const std::size_t start = keep_first ? 1 : 0;
    const std::size_t stop = keep_last ? rows.size() - 1 : rows.size();
    for (std::size_t i = start; i < stop; ++i) {
      mask[static_cast<std::size_t>(rows[i])] = true;
    }
  }
  return Shelf(bool_series_from_keep(mask))
      .label().set(scoped.labels().values())
      .name("duplicated");
}

Shelf DataFrame::repeated() const {
  return repeated({});
}

Shelf DataFrame::repeated(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return duplicated(features, false, false).name("repeated");
}

DataFrame DataFrame::drop_duplicates(bool keep_first,
                                     bool keep_last) const {
  return drop_duplicates({}, keep_first, keep_last);
}

DataFrame DataFrame::drop_duplicates(pluss::msharp::RangeView::Of<std::string_view> features,
                                     bool keep_first,
                                     bool keep_last) const {
  const auto duplicated_mask = duplicated(features, keep_first, keep_last).as_series();
  return filter(duplicated_mask.logical_not());
}

DataFrameView DataFrame::corr(CorrMethod method, bool render) const {
  return corr({}, method, render);
}

DataFrameView DataFrame::corr(bool render) const {
  return corr({}, CorrMethod::Pearson, render);
}

DataFrameView DataFrame::corr(pluss::msharp::RangeView::Of<std::string_view> features, bool render) const {
  return corr(features, CorrMethod::Pearson, render);
}

DataFrameView DataFrame::corr(pluss::msharp::RangeView::Of<std::string_view> features,
                              CorrMethod method,
                              bool render) const {
  const auto& src = impl_ref_();

  std::vector<std::string> names;
  if (features.size() == 0) {
    names.reserve(src.names_.size());
    for (std::size_t i = 0; i < src.names_.size(); ++i) {
      const auto& col = src.columns_[i];
      if (col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series())) {
        names.push_back(src.names_[i]);
      }
    }
  } else {
    std::unordered_set<std::string> seen;
    seen.reserve(features.size());
    names.reserve(features.size());
    for (const auto feature : features) {
      const auto key = owned_name(feature);
      PLUSS_CHECK(!key.empty(), "DataFrame::corr: feature name cannot be empty");
      if (!seen.insert(key).second) {
        continue;
      }
      const auto it = src.name_to_idx_.find(key);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::corr: unknown feature '" + key + "'", key, pluss::exception::map_keys(src.name_to_idx_));
      const auto& col = src.columns_[it->second];
      PLUSS_CHECK(col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series()),
                  "DataFrame::corr: feature '" + key + "' must be numeric");
      names.push_back(key);
    }
  }

  PLUSS_CHECK(!names.empty(), "DataFrame::corr: no numeric features");

  const auto feature_count = names.size();
  std::vector<Shelf> numeric_shelves;
  numeric_shelves.reserve(feature_count);
  for (const auto& name : names) {
    numeric_shelves.push_back(src.columns_[src.name_to_idx_.at(name)]);
  }

  ShelfCorrMethod shelf_method = ShelfCorrMethod::Pearson;
  switch (method) {
    case CorrMethod::Pearson:
      shelf_method = ShelfCorrMethod::Pearson;
      break;
    case CorrMethod::Spearman:
      shelf_method = ShelfCorrMethod::Spearman;
      break;
    case CorrMethod::KendallTau:
      shelf_method = ShelfCorrMethod::KendallTau;
      break;
    default:
      shelf_method = ShelfCorrMethod::Pearson;
      break;
  }

  const double nan = std::numeric_limits<double>::quiet_NaN();
  std::vector<double> corr_matrix(feature_count * feature_count, nan);
  // The pairs do not depend on one another: with enough cells to pay for it (common/FanOut.h) they are done side by side.
  std::vector<std::pair<std::size_t, std::size_t>> pairs;
  for (std::size_t i = 0; i < feature_count; ++i) {
    for (std::size_t j = i; j < feature_count; ++j) pairs.emplace_back(i, j);
  }
  bool on_cpu = true;  // a feature on a device keeps to the calling thread
  for (const auto& shelf : numeric_shelves) on_cpu = on_cpu && shelf.as_series().platform() == pluss::codem::Platform::CPU;
  const auto work = [&](std::int64_t p) {
    const auto [i, j] = pairs[static_cast<std::size_t>(p)];
    const double corr = numeric_shelves[i].corr(numeric_shelves[j], shelf_method);
    corr_matrix[i * feature_count + j] = corr;
    corr_matrix[j * feature_count + i] = corr;
  };
  const auto npairs = static_cast<std::int64_t>(pairs.size());
  if (on_cpu && shelf_method == ShelfCorrMethod::Pearson) {
    pluss::mic::for_each_piece(npairs, npairs * src.nrows_, src.nrows_, work);
  } else {
    for (std::int64_t p = 0; p < npairs; ++p) work(p);
  }

  std::vector<std::pair<std::string, Shelf>> out_cols;
  out_cols.reserve(feature_count);
  for (std::size_t c = 0; c < feature_count; ++c) {
    std::vector<double> col(feature_count, nan);
    for (std::size_t r = 0; r < feature_count; ++r) {
      col[r] = corr_matrix[r * feature_count + c];
    }
    out_cols.emplace_back(names[c], make_f64_shelf(col));
  }

  auto out = DataFrame(std::move(out_cols), make_note_shelf(names));
  return DataFrameView(std::move(out), render, "corr", title());
}

namespace {
// The public call a missing-value operation belongs to, so an error names the call the user made.
const char* missing_call_name(DataFrame::MissingOp op) {
  using Op = DataFrame::MissingOp;
  switch (op) {
    case Op::Fill: return "DataFrame::fillnull";
    case Op::ForwardFill: return "DataFrame::ffill";
    case Op::BackwardFill: return "DataFrame::bfill";
    case Op::DropAny: case Op::DropAll: return "DataFrame::dropnull";
    case Op::IsNull: return "DataFrame::isnull";
    case Op::NotNull: return "DataFrame::notnull";
    case Op::Invalid: return "DataFrame::invalid";
    case Op::IsNan: return "DataFrame::isnan";
    case Op::NotNan: return "DataFrame::notnan";
    case Op::DropNanAny: case Op::DropNanAll: return "DataFrame::dropnan";
    case Op::FillNan: return "DataFrame::fillnan";
    case Op::IsInf: return "DataFrame::isinf";
    case Op::NotInf: return "DataFrame::notinf";
    case Op::DropInfAny: case Op::DropInfAll: return "DataFrame::dropinf";
    case Op::FillInf: return "DataFrame::fillinf";
    case Op::IsPosInf: return "DataFrame::isposinf";
    case Op::IsNegInf: return "DataFrame::isneginf";
    case Op::FillPosInf: return "DataFrame::fillposinf";
    case Op::FillNegInf: return "DataFrame::fillneginf";
    case Op::DropPosInfAny: case Op::DropPosInfAll: return "DataFrame::dropposinf";
    case Op::DropNegInfAny: case Op::DropNegInfAll: return "DataFrame::dropneginf";
  }
  return "DataFrame::missing";
}
}  // namespace

DataFrame DataFrame::missing(const MissingSpec& spec) const {
  const auto& src = impl_ref_();
  std::vector<std::size_t> target_indices;
  target_indices.reserve(spec.features.empty() ? src.names_.size() : spec.features.size());

  if (spec.features.empty()) {
    for (std::size_t i = 0; i < src.names_.size(); ++i) {
      target_indices.push_back(i);
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(spec.features.size());
    for (const auto& name : spec.features) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), std::string(missing_call_name(spec.op)) + ": unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (seen.insert(it->second).second) {
        target_indices.push_back(it->second);
      }
    }
  }

  std::vector<bool> is_target(src.names_.size(), false);
  for (const auto idx : target_indices) {
    is_target[idx] = true;
  }

  // NaN and infinity operations. The float columns among the targets are packed into matrices (one per dtype and platform), so
  // a single Series operation covers a whole batch of columns; the rule for what counts as NaN or infinite is in NonFinite.h.
  std::optional<nonfinite::Kind> nonfinite_kind;
  bool mask_op = false;
  bool negate = false;
  bool drop_op = false;
  bool drop_all = false;
  bool fill_op = false;
  switch (spec.op) {
    case MissingOp::IsNan: nonfinite_kind = nonfinite::Kind::Nan; mask_op = true; break;
    case MissingOp::NotNan: nonfinite_kind = nonfinite::Kind::Nan; mask_op = true; negate = true; break;
    case MissingOp::DropNanAny: nonfinite_kind = nonfinite::Kind::Nan; drop_op = true; break;
    case MissingOp::DropNanAll: nonfinite_kind = nonfinite::Kind::Nan; drop_op = true; drop_all = true; break;
    case MissingOp::FillNan: nonfinite_kind = nonfinite::Kind::Nan; fill_op = true; break;
    case MissingOp::IsInf: nonfinite_kind = nonfinite::Kind::Inf; mask_op = true; break;
    case MissingOp::IsPosInf: nonfinite_kind = nonfinite::Kind::PosInf; mask_op = true; break;
    case MissingOp::IsNegInf: nonfinite_kind = nonfinite::Kind::NegInf; mask_op = true; break;
    case MissingOp::NotInf: nonfinite_kind = nonfinite::Kind::Inf; mask_op = true; negate = true; break;
    case MissingOp::DropInfAny: nonfinite_kind = nonfinite::Kind::Inf; drop_op = true; break;
    case MissingOp::DropInfAll: nonfinite_kind = nonfinite::Kind::Inf; drop_op = true; drop_all = true; break;
    case MissingOp::DropPosInfAny: nonfinite_kind = nonfinite::Kind::PosInf; drop_op = true; break;
    case MissingOp::DropPosInfAll: nonfinite_kind = nonfinite::Kind::PosInf; drop_op = true; drop_all = true; break;
    case MissingOp::DropNegInfAny: nonfinite_kind = nonfinite::Kind::NegInf; drop_op = true; break;
    case MissingOp::DropNegInfAll: nonfinite_kind = nonfinite::Kind::NegInf; drop_op = true; drop_all = true; break;
    case MissingOp::FillInf: nonfinite_kind = nonfinite::Kind::Inf; fill_op = true; break;
    case MissingOp::FillPosInf: nonfinite_kind = nonfinite::Kind::PosInf; fill_op = true; break;
    case MissingOp::FillNegInf: nonfinite_kind = nonfinite::Kind::NegInf; fill_op = true; break;
    default: break;
  }
  if (nonfinite_kind.has_value()) {
    const auto kind = *nonfinite_kind;

    // One batch per column that can hold NaN or infinity: the operations below work cell by cell, so a column is used as it is
    // (no copy into a matrix and back).
    struct Batch {
      std::size_t column;                     // position in the frame
      pluss::Series values;                   // [rows]
      std::optional<pluss::Series> present;   // [rows] validity; empty when the column has no null
    };
    std::vector<Batch> batches;
    for (const auto idx : target_indices) {
      const auto& col = src.columns_[idx];
      if (col.kind() == ShelfKind::Series && nonfinite::can_hold(col.as_series())) {
        batches.push_back(Batch{idx, col.as_series(),
                                detail::has_mask(col)
                                    ? std::optional<pluss::Series>(shelf_valid_on_platform_(col, col.as_series().platform()))
                                    : std::nullopt});
      }
    }

    if (mask_op) {
      std::vector<std::optional<pluss::Series>> column_flags(src.names_.size());
      for (const auto& batch : batches) {
        auto flagged = nonfinite::flags(batch.values, kind, batch.present);
        if (negate) {
          flagged = flagged.logical_not();
        }
        column_flags[batch.column] = std::move(flagged);
      }
      std::vector<std::string> out_names;
      std::vector<Shelf> out_shelves;
      out_names.reserve(target_indices.size());
      out_shelves.reserve(target_indices.size());
      for (const auto idx : target_indices) {
        out_names.push_back(src.names_[idx]);
        if (column_flags[idx].has_value()) {
          out_shelves.push_back(Shelf(*column_flags[idx]));
        } else {
          // A column that cannot hold NaN / infinity (integer, bool, text, time): never flagged.
          auto none = pluss::series::zeros({src.columns_[idx].size()}, pluss::codem::ScalarType::Bool);
          out_shelves.push_back(Shelf(negate ? none.logical_not() : none));
        }
      }
      return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
          std::move(out_names), std::move(out_shelves), src.cases_, src.title_, src.case_axis_));
    }

    if (drop_op) {
      if (src.nrows_ == 0 || target_indices.empty()) {
        return *this;
      }
      const auto targets = static_cast<std::int64_t>(target_indices.size());
      // A row is flagged by the columns that hold NaN or infinity in it: any of them (for `any`), or every selected one (for `all`).
      std::optional<pluss::Series> combined;
      for (const auto& batch : batches) {
        const auto flagged = nonfinite::flags(batch.values, kind, batch.present);
        combined = !combined.has_value() ? flagged : (drop_all ? combined->logical_and(flagged) : combined->logical_or(flagged));
      }
      if (!combined.has_value()) {
        return *this; // no selected column can hold NaN / infinity
      }
      if (drop_all && static_cast<std::int64_t>(batches.size()) < targets) {
        return *this; // a column that never holds one means "every selected column is flagged" never holds
      }
      return filter(combined->logical_not());
    }

    if (fill_op) {
      PLUSS_CHECK(spec.value.has_value(), std::string(missing_call_name(spec.op)) + ": value must be provided");
      std::vector<Shelf> out_cols = src.columns_;
      for (const auto& batch : batches) {
        const auto flagged = nonfinite::flags(batch.values, kind, batch.present);
        const auto column = nonfinite::fill(batch.values, flagged, *spec.value);
        const auto idx = batch.column;
        out_cols[idx] = detail::has_mask(src.columns_[idx])
                            ? Shelf(column, *detail::validity_mask(src.columns_[idx]))
                            : Shelf(column);
      }
      return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
          src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
    }
  }

  if (spec.op == MissingOp::IsNull || spec.op == MissingOp::NotNull ||
      spec.op == MissingOp::Invalid) {
    std::vector<std::pair<std::string, Shelf>> out_cols;
    out_cols.reserve(target_indices.size());
    for (const auto idx : target_indices) {
      const auto mask = spec.op == MissingOp::IsNull
                            ? src.columns_[idx].isnull()
                            : spec.op == MissingOp::NotNull
                                  ? src.columns_[idx].notnull()
                                  : src.columns_[idx].invalid();
      out_cols.emplace_back(src.names_[idx], mask);
    }
    std::vector<std::string> out_names;
    std::vector<Shelf> out_shelves;
    out_names.reserve(out_cols.size());
    out_shelves.reserve(out_cols.size());
    for (auto& [name, shelf] : out_cols) {
      out_names.push_back(std::move(name));
      out_shelves.push_back(std::move(shelf));
    }
    return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
        std::move(out_names), std::move(out_shelves), src.cases_, src.title_, src.case_axis_));
  }

  if (spec.op == MissingOp::DropAny || spec.op == MissingOp::DropAll) {
    if (src.nrows_ == 0 || target_indices.empty()) {
      return *this;
    }

    std::optional<pluss::Series> keep = std::nullopt;
    for (const auto idx : target_indices) {
      const auto valid = src.columns_[idx].notnull().as_series();
      if (!keep.has_value()) {
        keep = valid;
        continue;
      }
      keep = spec.op == MissingOp::DropAny ? keep->logical_and(valid) : keep->logical_or(valid);
    }

    if (!keep.has_value()) {
      return *this;
    }
    return filter(*keep);
  }

  if (spec.op == MissingOp::Fill) {
    PLUSS_CHECK(spec.value.has_value(), std::string(missing_call_name(spec.op)) + ": value must be provided");
  }

  std::vector<Shelf> out_cols;
  out_cols.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    const auto& col = src.columns_[i];
    if (!is_target[i]) {
      out_cols.push_back(col);
      continue;
    }

    switch (spec.op) {
      case MissingOp::Fill:
        if (col.kind() == ShelfKind::Series) {
          out_cols.push_back(col.fillnull(*spec.value));
        } else {
          out_cols.push_back(col);
        }
        break;
      case MissingOp::ForwardFill:
        out_cols.push_back(col.ffill());
        break;
      case MissingOp::BackwardFill:
        out_cols.push_back(col.bfill());
        break;
      default:
        out_cols.push_back(col);
        break;
    }
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::missing(
    MissingOp op,
    pluss::msharp::RangeView::Of<std::string_view> features,
    std::optional<double> value) const {
  MissingSpec spec;
  spec.op = op;
  spec.features = normalize_name_list(features);
  spec.value = value;
  return missing(spec);
}

DataFrame DataFrame::isnull(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::IsNull, features);
}

DataFrame DataFrame::notnull(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::NotNull, features);
}

DataFrame DataFrame::invalid(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::Invalid, features);
}

DataFrame DataFrame::isnan(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::IsNan, features);
}

DataFrame DataFrame::notnan(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::NotNan, features);
}

DataFrame DataFrame::dropnan(pluss::msharp::RangeView::Of<std::string_view> features, bool all) const {
  return missing(all ? MissingOp::DropNanAll : MissingOp::DropNanAny, features);
}

DataFrame DataFrame::fillnan(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("DataFrame::fillnan");
  return missing(MissingOp::FillNan, {}, value);
}

DataFrame DataFrame::fillnan(const pluss::mic::FillValue& fill_value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const double value = fill_value.number("DataFrame::fillnan");
  return missing(MissingOp::FillNan, features, value);
}

DataFrame DataFrame::fillinvalid(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("DataFrame::fillinvalid");
  return fillnull(value).fillnan(value).fillinf(value);
}

DataFrame DataFrame::fillinvalid(const pluss::mic::FillValue& fill_value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const double value = fill_value.number("DataFrame::fillinvalid");
  return fillnull(value, features).fillnan(value, features).fillinf(value, features);
}

DataFrame DataFrame::dropinvalid(pluss::msharp::RangeView::Of<std::string_view> features, bool all) const {
  const auto flagged = invalid(features);
  const auto names = flagged.features();
  if (names.empty()) {
    return *this;
  }
  auto counts = flagged.features(names.front()).as_series().to(pluss::codem::ScalarType::Int64);
  for (std::size_t i = 1; i < names.size(); ++i) {
    counts = counts + flagged.features(names[i]).as_series().to(pluss::codem::ScalarType::Int64);
  }
  const auto drop = all ? counts.eq(static_cast<double>(names.size())) : counts.gt(0.0);
  return filter(Shelf(drop.logical_not()));
}

DataFrame DataFrame::count_kinds() const {
  std::vector<Shelf> columns;
  columns.reserve(features().size());
  for (const auto& name : features()) {
    columns.push_back(features(name));
  }
  return detail::kind_counts_frame(features(), columns);
}

DataFrame detail::kind_counts_frame(const std::vector<std::string>& names, const std::vector<Shelf>& columns) {
  std::vector<KindCounts> counts;
  counts.reserve(columns.size());
  for (const auto& col : columns) counts.push_back({col.nnull(), col.nnan(), col.nposinf(), col.nneginf(), col.size()});
  return kind_counts_frame(names, counts);
}

DataFrame detail::kind_counts_frame(const std::vector<std::string>& names, const std::vector<KindCounts>& counts) {
  PLUSS_CHECK(names.size() == counts.size(), "count_kinds: one name per column is required");
  std::vector<std::int64_t> n_null, n_nan, n_posinf, n_neginf, n_finite, n_total;
  for (const auto& c : counts) {
    n_null.push_back(c.null);
    n_nan.push_back(c.nan);
    n_posinf.push_back(c.posinf);
    n_neginf.push_back(c.neginf);
    n_finite.push_back(c.total - c.null - c.nan - c.posinf - c.neginf);
    n_total.push_back(c.total);
  }
  std::vector<std::pair<std::string, Shelf>> cols;
  cols.emplace_back("null", Shelf(pluss::make_series(n_null)));
  cols.emplace_back("nan", Shelf(pluss::make_series(n_nan)));
  cols.emplace_back("posinf", Shelf(pluss::make_series(n_posinf)));
  cols.emplace_back("neginf", Shelf(pluss::make_series(n_neginf)));
  cols.emplace_back("finite", Shelf(pluss::make_series(n_finite)));
  cols.emplace_back("total", Shelf(pluss::make_series(n_total)));
  return DataFrame(std::move(cols), Shelf(pluss::make_note(names)));
}

DataFrame DataFrame::isinf(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::IsInf, features);
}

DataFrame DataFrame::isposinf(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::IsPosInf, features);
}

DataFrame DataFrame::isneginf(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::IsNegInf, features);
}

DataFrame DataFrame::notinf(pluss::msharp::RangeView::Of<std::string_view> features) const {
  return missing(MissingOp::NotInf, features);
}

DataFrame DataFrame::dropinf(pluss::msharp::RangeView::Of<std::string_view> features, bool all) const {
  return missing(all ? MissingOp::DropInfAll : MissingOp::DropInfAny, features);
}

DataFrame DataFrame::dropposinf(pluss::msharp::RangeView::Of<std::string_view> features, bool all) const {
  return missing(all ? MissingOp::DropPosInfAll : MissingOp::DropPosInfAny, features);
}

DataFrame DataFrame::dropneginf(pluss::msharp::RangeView::Of<std::string_view> features, bool all) const {
  return missing(all ? MissingOp::DropNegInfAll : MissingOp::DropNegInfAny, features);
}

DataFrame DataFrame::fillinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("DataFrame::fillinf");
  return missing(MissingOp::FillInf, {}, value);
}

DataFrame DataFrame::fillposinf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("DataFrame::fillposinf");
  return missing(MissingOp::FillPosInf, {}, value);
}

DataFrame DataFrame::fillneginf(const pluss::mic::FillValue& fill_value) const {
  const double value = fill_value.number("DataFrame::fillneginf");
  return missing(MissingOp::FillNegInf, {}, value);
}

DataFrame DataFrame::fillinf(const pluss::mic::FillValue& fill_value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const double value = fill_value.number("DataFrame::fillinf");
  return missing(MissingOp::FillInf, features, value);
}

DataFrame DataFrame::fillposinf(const pluss::mic::FillValue& fill_value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const double value = fill_value.number("DataFrame::fillposinf");
  return missing(MissingOp::FillPosInf, features, value);
}

DataFrame DataFrame::fillneginf(const pluss::mic::FillValue& fill_value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const double value = fill_value.number("DataFrame::fillneginf");
  return missing(MissingOp::FillNegInf, features, value);
}

DataFrame DataFrame::shownull(Axis axis, bool all) const {
  const auto& src = impl_ref_();
  if (src.columns_.empty()) {
    return axis == Axis::Feature ? *this : slice(0, 0);
  }

  std::vector<std::size_t> target_indices;
  target_indices.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    target_indices.push_back(i);
  }

  if (axis == Axis::Case) {
    const auto valid = validity_matrix_(src, target_indices, "DataFrame::shownull");
    const auto counts = valid.to(pluss::codem::ScalarType::Int64).sum(1);
    const auto keep =
        all ? counts.eq(0.0) : counts.lt(static_cast<double>(target_indices.size()));
    return filter(keep);
  }

  PLUSS_CHECK(axis == Axis::Feature, "DataFrame::shownull: axis must be Axis::Case or Axis::Feature");
  const auto valid = validity_matrix_(src, target_indices, "DataFrame::shownull");
  const auto non_null_by_feature = valid.to(pluss::codem::ScalarType::Int64).sum(0).host<std::int64_t>();

  std::vector<std::size_t> keep_indices;
  keep_indices.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    const auto non_null = non_null_by_feature[i];
    const bool keep =
        all ? (non_null == 0) : (non_null < src.nrows_);
    if (keep) {
      keep_indices.push_back(i);
    }
  }
  return project_feature_positions_(*this, keep_indices);
}

DataFrame DataFrame::cast(pluss::msharp::RangeView::Of<CastSpec> specs) const {
  if (specs.size() == 0) {
    return *this;
  }

  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  std::unordered_set<std::string> seen;
  seen.reserve(specs.size());

  for (const auto& spec : specs) {
    PLUSS_CHECK(!spec.feature.empty(), "DataFrame::cast: feature name cannot be empty");
    const auto it = src.name_to_idx_.find(spec.feature);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::cast: unknown feature '" + spec.feature + "'", spec.feature, pluss::exception::map_keys(src.name_to_idx_));
    if (!seen.insert(spec.feature).second) {
      continue;
    }
    out_cols[it->second] = cast_shelf_target_(src.columns_[it->second], spec.target, spec.options);
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::cast(
    pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>> feature_dtypes) const {
  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  std::unordered_set<std::string> seen;
  seen.reserve(feature_dtypes.size());
  for (const auto& [name, dtype] : feature_dtypes) {
    const auto key = owned_name(name);
    PLUSS_CHECK(!key.empty(), "DataFrame::cast: feature name cannot be empty");
    const auto it = src.name_to_idx_.find(key);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::cast: unknown feature '" + key + "'", key, pluss::exception::map_keys(src.name_to_idx_));
    if (!seen.insert(key).second) {
      continue;
    }
    out_cols[it->second] = src.columns_[it->second].astype(dtype);
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::cast(
    std::initializer_list<std::pair<std::string_view, pluss::codem::ScalarType>> feature_dtypes) const {
  return cast(pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>>(feature_dtypes));
}

DataFrame DataFrame::cast(
    pluss::msharp::RangeView::Of<std::pair<std::string_view, ShelfCastTarget>> feature_targets) const {
  if (feature_targets.size() == 0) {
    return *this;
  }

  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  std::unordered_set<std::string> seen;
  seen.reserve(feature_targets.size());
  for (const auto& [name, target] : feature_targets) {
    const auto key = owned_name(name);
    PLUSS_CHECK(!key.empty(), "DataFrame::cast: feature name cannot be empty");
    const auto it = src.name_to_idx_.find(key);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::cast: unknown feature '" + key + "'", key, pluss::exception::map_keys(src.name_to_idx_));
    if (!seen.insert(key).second) {
      continue;
    }
    out_cols[it->second] = cast_shelf_target_(src.columns_[it->second], target);
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::cast(
    std::initializer_list<std::pair<std::string_view, ShelfCastTarget>> feature_targets) const {
  return cast(pluss::msharp::RangeView::Of<std::pair<std::string_view, ShelfCastTarget>>(feature_targets));
}

DataFrame DataFrame::astype(
    pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>> feature_dtypes) const {
  return cast(feature_dtypes);
}

DataFrame DataFrame::astype(
    std::initializer_list<std::pair<std::string_view, pluss::codem::ScalarType>> feature_dtypes) const {
  return astype(pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>>(feature_dtypes));
}

DataFrame DataFrame::window(pluss::msharp::RangeView::Of<WindowSpec> specs, bool keep_input) const {
  PLUSS_CHECK(specs.size() != 0, "DataFrame::window: at least one WindowSpec is required");
  const auto& src = impl_ref_();

  std::vector<std::pair<std::string, Shelf>> computed;
  computed.reserve(specs.size());

  std::unordered_set<std::string> names_seen;
  if (keep_input) {
    names_seen.insert(src.names_.begin(), src.names_.end());
  }

  for (const auto& spec : specs) {
    PLUSS_CHECK(!spec.feature.empty(), "DataFrame::window: WindowSpec.feature cannot be empty");
    const auto it = src.name_to_idx_.find(spec.feature);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::window: unknown feature '" + spec.feature + "'", spec.feature, pluss::exception::map_keys(src.name_to_idx_));
    PLUSS_CHECK(spec.window > 0, "DataFrame::window: WindowSpec.window must be > 0");
    PLUSS_CHECK(spec.min_periods > 0, "DataFrame::window: WindowSpec.min_periods must be > 0");

    auto out_name = spec.output;
    if (out_name.empty()) {
      out_name = pluss::tils::OutputEngine::format("{}_{}_{}", spec.feature, window_op_name(spec.op), spec.window);
    }

    if (!keep_input) {
      PLUSS_CHECK(names_seen.insert(out_name).second,
                  "DataFrame::window: duplicate output feature '" + out_name + "'");
    }

    computed.emplace_back(
        out_name,
        src.columns_[it->second].window(spec.window, spec.op, spec.min_periods));
  }

  if (!keep_input) {
    return DataFrame(std::move(computed), src.cases_);
  }

  auto out_names = src.names_;
  auto out_cols = src.columns_;
  auto out_name_to_idx = src.name_to_idx_;

  for (auto& [name, shelf] : computed) {
    const auto it = out_name_to_idx.find(name);
    if (it != out_name_to_idx.end()) {
      out_cols[it->second] = std::move(shelf);
      continue;
    }
    const auto next = out_cols.size();
    out_name_to_idx.emplace(name, next);
    out_names.push_back(name);
    out_cols.push_back(std::move(shelf));
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      std::move(out_names), std::move(out_cols), src.cases_));
}

DataFrame DataFrame::rolling(pluss::msharp::RangeView::Of<WindowSpec> specs, bool keep_input) const {
  return window(specs, keep_input);
}

DataFrame DataFrame::fillnull(double value) const {
  MissingSpec spec;
  spec.op = MissingOp::Fill;
  spec.value = value;
  return missing(spec);
}

DataFrame DataFrame::fillnull(double value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  MissingSpec spec;
  spec.op = MissingOp::Fill;
  spec.value = value;
  spec.features = normalize_name_list(features);
  return missing(spec);
}

DataFrame DataFrame::fillnull(std::string_view value) const {
  return fillnull(value, {});
}

DataFrame DataFrame::fillnull(std::string_view value, pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  std::unordered_set<std::size_t> target_indices;

  if (features.size() == 0) {
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      if (src.columns_[i].kind() == ShelfKind::Note) {
        target_indices.insert(i);
      }
    }
  } else {
    for (const auto& name : normalize_name_list(features)) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::fillnull(string): unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      target_indices.insert(it->second);
    }
  }

  if (target_indices.empty()) {
    return *this;
  }

  std::vector<Shelf> out_cols = src.columns_;
  bool changed = false;
  for (const auto idx : target_indices) {
    auto& col = out_cols[idx];
    if (col.kind() == ShelfKind::Note && col.has_mask()) {
      col = col.fillnull(value);
      changed = true;
    }
  }

  if (!changed) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::fillnull(const pluss::Timeline& value) const {
  return fillnull(value, {});
}

DataFrame DataFrame::fillnull(
    const pluss::Timeline& value,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  std::unordered_set<std::size_t> target_indices;

  if (features.size() == 0) {
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      const auto kind = src.columns_[i].kind();
      if (kind == ShelfKind::Timeline) {
        target_indices.insert(i);
      }
    }
  } else {
    for (const auto& name : normalize_name_list(features)) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::fillnull(Timeline): unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      target_indices.insert(it->second);
    }
  }

  if (target_indices.empty()) {
    return *this;
  }

  std::vector<Shelf> out_cols = src.columns_;
  bool changed = false;
  for (const auto idx : target_indices) {
    auto& col = out_cols[idx];
    const auto kind = col.kind();
    if (kind == ShelfKind::Timeline && col.has_mask()) {
      col = col.fillnull(value);
      changed = true;
    }
  }

  if (!changed) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::fillnull(const pluss::Duration& value) const {
  return fillnull(value, {});
}

DataFrame DataFrame::fillnull(
    const pluss::Duration& value,
    pluss::msharp::RangeView::Of<std::string_view> features) const {
  const auto& src = impl_ref_();
  std::unordered_set<std::size_t> target_indices;
  if (features.size() == 0) {
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      if (src.columns_[i].kind() == ShelfKind::Duration) {
        target_indices.insert(i);
      }
    }
  } else {
    for (const auto& name : normalize_name_list(features)) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(),
                  "DataFrame::fillnull(Duration): unknown feature '" + name + "'");
      target_indices.insert(it->second);
    }
  }
  if (target_indices.empty()) {
    return *this;
  }

  std::vector<Shelf> out_cols = src.columns_;
  bool changed = false;
  for (const auto idx : target_indices) {
    auto& col = out_cols[idx];
    if (col.kind() == ShelfKind::Duration) {
      col = col.fillnull(value);
      changed = true;
    }
  }
  if (!changed) {
    return *this;
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::fillnull(pluss::msharp::RangeView::Of<FillSpec> specs) const {
  if (specs.size() == 0) {
    return *this;
  }

  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  std::unordered_set<std::string> seen;
  seen.reserve(specs.size());

  for (const auto& spec : specs) {
    PLUSS_CHECK(!spec.feature.empty(), "DataFrame::fillnull: FillSpec.feature cannot be empty");
    const auto it = src.name_to_idx_.find(spec.feature);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::fillnull: unknown feature '" + spec.feature + "'", spec.feature, pluss::exception::map_keys(src.name_to_idx_));
    PLUSS_CHECK(spec.value.defined(), "DataFrame::fillnull: FillSpec.value is undefined for feature '" + spec.feature + "'");
    if (!seen.insert(spec.feature).second) {
      continue;
    }
    const auto& col = src.columns_[it->second];
    out_cols[it->second] = col.put(col.isnull(), spec.value);
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame& DataFrame::fillnull_(double value) {
  auto& w = mut_impl_();
  for (auto& c : w.columns_) {
    if (c.kind() == ShelfKind::Series && c.has_mask()) {
      c.fillnull_(value);
    }
  }
  return *this;
}

DataFrame& DataFrame::fillnull_(std::string_view value) {
  auto& w = mut_impl_();
  for (auto& c : w.columns_) {
    if (c.kind() == ShelfKind::Note && c.has_mask()) {
      c.fillnull_(value);
    }
  }
  return *this;
}

DataFrame& DataFrame::fillnull_(const pluss::Timeline& value) {
  auto& w = mut_impl_();
  for (auto& c : w.columns_) {
    const auto kind = c.kind();
    if (kind == ShelfKind::Timeline && c.has_mask()) {
      c.fillnull_(value);
    }
  }
  return *this;
}

DataFrame& DataFrame::fillnull_(const pluss::Duration& value) {
  auto& writable = mut_impl_();
  for (auto& column : writable.columns_) {
    if (column.kind() == ShelfKind::Duration) {
      column.fillnull_(value);
    }
  }
  return *this;
}

DataFrame DataFrame::dropnull(pluss::msharp::RangeView::Of<std::string_view> features,
                              bool all) const {
  return missing(all ? MissingOp::DropAll : MissingOp::DropAny, features);
}

DataFrame DataFrame::dropnull(const DropOptions& options) const {
  PLUSS_CHECK(options.threshold >= -1, "DataFrame::dropnull: threshold must be -1 or >= 0");
  const auto& src = impl_ref_();

  std::vector<std::size_t> target_indices;
  target_indices.reserve(options.features.empty() ? src.names_.size() : options.features.size());
  if (options.features.empty()) {
    for (std::size_t i = 0; i < src.names_.size(); ++i) {
      target_indices.push_back(i);
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(options.features.size());
    for (const auto& name : options.features) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::dropnull: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (seen.insert(it->second).second) {
        target_indices.push_back(it->second);
      }
    }
  }

  if (target_indices.empty()) {
    return *this;
  }

  if (options.axis == Axis::Case) {
    // Each case counts its observed cells straight from the validity flags of the features (a feature with no mask adds one to every case),
    // with no matrix of flags packed.
    bool flags_in_place = src.nrows_ > 0;
    const auto rows = src.nrows_;
    auto counted = pluss::series::zeros({rows}, pluss::codem::ScalarType::Int32);
    auto* counts_out = reinterpret_cast<std::int32_t*>(counted.raw_data());
    std::int64_t always = 0;  // features with no mask observe every case
    for (const auto idx : target_indices) {
      if (!detail::has_mask(src.columns_[idx])) {
        ++always;
      } else if (flags_in_place) {
        flags_in_place = detail::add_observed_cases(src.columns_[idx], counts_out);
      }
    }
    if (flags_in_place) {
      const auto needed = options.threshold >= 0 ? static_cast<std::int64_t>(options.threshold)
                          : options.all           ? std::int64_t{1}
                                                  : static_cast<std::int64_t>(target_indices.size());
      auto keep_flags = pluss::series::empty({rows}, pluss::codem::ScalarType::Bool);
      auto* keep_out = reinterpret_cast<bool*>(keep_flags.raw_data());
      for (std::int64_t i = 0; i < rows; ++i) keep_out[i] = static_cast<std::int64_t>(counts_out[i]) + always >= needed;
      return filter(keep_flags);
    }
    const auto valid = validity_matrix_(src, target_indices, "DataFrame::dropnull");
    const auto counts = valid.to(pluss::codem::ScalarType::Int64).sum(1);
    pluss::Series keep = pluss::series::undefined();
    if (options.threshold >= 0) {
      keep = counts.ge(static_cast<double>(options.threshold));
    } else if (options.all) {
      keep = counts.gt(0.0);
    } else {
      keep = counts.eq(static_cast<double>(target_indices.size()));
    }
    return filter(keep);
  }

  PLUSS_CHECK(options.axis == Axis::Feature, "DataFrame::dropnull: axis must be Axis::Case or Axis::Feature");
  std::vector<bool> candidate(src.names_.size(), false);
  for (const auto idx : target_indices) {
    candidate[idx] = true;
  }
  const auto valid = validity_matrix_(src, target_indices, "DataFrame::dropnull");
  const auto non_null_by_target = valid.to(pluss::codem::ScalarType::Int64).sum(0).host<std::int64_t>();
  std::unordered_map<std::size_t, std::int64_t> target_counts;
  target_counts.reserve(target_indices.size());
  for (std::size_t pos = 0; pos < target_indices.size(); ++pos) {
    target_counts.emplace(target_indices[pos], non_null_by_target[pos]);
  }

  std::vector<std::string> out_names;
  std::vector<Shelf> out_cols;
  out_names.reserve(src.names_.size());
  out_cols.reserve(src.columns_.size());
  for (std::size_t i = 0; i < src.names_.size(); ++i) {
    bool keep = true;
    if (candidate[i]) {
      const auto non_null = target_counts.at(i);
      if (options.threshold >= 0) {
        keep = non_null >= options.threshold;
      } else if (options.all) {
        keep = non_null > 0;
      } else {
        keep = non_null == src.nrows_;
      }
    }
    if (keep) {
      out_names.push_back(src.names_[i]);
      out_cols.push_back(src.columns_[i]);
    }
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      std::move(out_names), std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::ffill(std::int64_t limit) const {
  FillOptions options;
  options.limit = limit;
  return ffill(options);
}

DataFrame DataFrame::ffill(const FillOptions& options) const {
  PLUSS_CHECK(options.limit == -1 || options.limit >= 0, "DataFrame::ffill: limit must be -1 or >= 0");
  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  if (options.features.empty()) {
    for (auto& col : out_cols) {
      col = col.ffill(options.limit);
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(options.features.size());
    for (const auto& name : options.features) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::ffill: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (seen.insert(it->second).second) {
        out_cols[it->second] = src.columns_[it->second].ffill(options.limit);
      }
    }
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::bfill(std::int64_t limit) const {
  FillOptions options;
  options.limit = limit;
  return bfill(options);
}

DataFrame DataFrame::bfill(const FillOptions& options) const {
  PLUSS_CHECK(options.limit == -1 || options.limit >= 0, "DataFrame::bfill: limit must be -1 or >= 0");
  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  if (options.features.empty()) {
    for (auto& col : out_cols) {
      col = col.bfill(options.limit);
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(options.features.size());
    for (const auto& name : options.features) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::bfill: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (seen.insert(it->second).second) {
        out_cols[it->second] = src.columns_[it->second].bfill(options.limit);
      }
    }
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::interp(pluss::msharp::RangeView::Of<std::string_view> features,
                            std::int64_t limit) const {
  FillOptions options;
  options.features = normalize_name_list(features);
  options.limit = limit;
  return interp(options);
}

DataFrame DataFrame::interp(const FillOptions& options) const {
  PLUSS_CHECK(options.limit == -1 || options.limit >= 0, "DataFrame::interp: limit must be -1 or >= 0");
  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;

  if (options.features.empty()) {
    for (std::size_t i = 0; i < src.columns_.size(); ++i) {
      if (src.columns_[i].kind() == ShelfKind::Series &&
          is_numeric_series_type(src.columns_[i].as_series())) {
        out_cols[i] = src.columns_[i].interp(options.limit);
      }
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(options.features.size());
    for (const auto& name : options.features) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::interp: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (!seen.insert(it->second).second) {
        continue;
      }
      PLUSS_CHECK(src.columns_[it->second].kind() == ShelfKind::Series &&
                      is_numeric_series_type(src.columns_[it->second].as_series()),
                  "DataFrame::interp: feature '" + name + "' must be a numeric Series");
      out_cols[it->second] = src.columns_[it->second].interp(options.limit);
    }
  }

  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrame DataFrame::mask(const Shelf& bool_mask,
                          pluss::msharp::RangeView::Of<std::string_view> features) const {
  return mask(bool_mask, features, row_mask_default_options_());
}

DataFrame DataFrame::mask(const Shelf& bool_mask,
                          const AlignOptions& options,
                          pluss::msharp::RangeView::Of<std::string_view> features) const {
  return mask(bool_mask, features, options);
}

DataFrame DataFrame::mask(const Shelf& bool_mask,
                          pluss::msharp::RangeView::Of<std::string_view> features,
                          const AlignOptions& options) const {
  PLUSS_CHECK(bool_mask.defined(), "DataFrame::mask: mask is undefined");
  const auto aligned_mask = prepare_mask_shelf_(impl_ref_(), bool_mask, "DataFrame::mask", options);
  PLUSS_CHECK(aligned_mask.kind() == ShelfKind::Series, "DataFrame::mask: mask must be a Series shelf");
  auto mask = aligned_mask.as_series();
  if (detail::has_mask(aligned_mask)) {
    auto valid = *detail::validity_mask(aligned_mask);
    if (valid.platform() != mask.platform()) {
      valid = valid.to(mask.platform());
    }
    mask = mask.logical_and(valid);
  }
  validate_bool_mask(mask, ncases(), "DataFrame::mask");

  const auto& src = impl_ref_();
  std::vector<Shelf> out_cols = src.columns_;
  const auto picked = normalize_name_list(features);
  if (picked.empty()) {
    for (auto& col : out_cols) {
      col = col.put(Shelf(mask), pluss::series::null);
    }
  } else {
    std::unordered_set<std::size_t> seen;
    seen.reserve(picked.size());
    for (const auto& name : picked) {
      const auto it = src.name_to_idx_.find(name);
      PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::mask: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
      if (seen.insert(it->second).second) {
        out_cols[it->second] = src.columns_[it->second].put(Shelf(mask), pluss::series::null);
      }
    }
  }
  return DataFrame(pluss::msharp::make_intrusive<detail::DataFrameImpl>(
      src.names_, std::move(out_cols), src.cases_, src.title_, src.case_axis_));
}

DataFrameView DataFrame::describe(bool render) const {
  const auto& src = impl_ref_();
  std::vector<std::pair<std::string, Shelf>> out_cols;
  out_cols.reserve(src.columns_.size());

  // The numeric columns, each summarized on its own (side by side when there are enough cells to pay for it).
  std::vector<std::size_t> picked;
  for (std::size_t i = 0; i < src.columns_.size(); ++i) {
    const auto& col = src.columns_[i];
    if (col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series())) {
      picked.push_back(i);
    }
  }
  const std::array<double, 3> quartiles{0.25, 0.50, 0.75};
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  // count, mean, std, min and the quartiles and max of the observed cells read where they are; nothing when a cell is NaN or the column is
  // not on the CPU (the general route below answers those).
  const auto summarize_in_place = [&](const Shelf& col) -> std::optional<std::vector<double>> {
    auto observed = detail::observed_doubles_of(col, true);
    if (!observed) return std::nullopt;
    auto& v = *observed;
    const auto n = static_cast<std::int64_t>(v.size());
    std::vector<double> stats{static_cast<double>(n), nan, nan, nan, nan, nan, nan, nan};
    if (n == 0) return stats;
    double sum = 0.0, lo = v[0], hi = v[0];
    for (const double x : v) {
      sum += x;
      lo = std::min(lo, x);
      hi = std::max(hi, x);
    }
    const double mean = sum / static_cast<double>(n);
    stats[1] = mean;
    if (n > 1) {
      double spread = 0.0;
      for (const double x : v) spread += (x - mean) * (x - mean);
      stats[2] = std::sqrt(spread / static_cast<double>(n - 1));
    }
    const auto q = detail::order_statistics(v, std::span<const double>(quartiles));
    stats[3] = lo;
    stats[4] = q[0];
    stats[5] = q[1];
    stats[6] = q[2];
    stats[7] = hi;
    return stats;
  };
  const auto summarize = [&](const Shelf& col) {
    if (auto fast = summarize_in_place(col)) return *fast;
    Shelf observed = col;
    if (col.has_mask()) {
      observed = col.filter(*col.validity_mask());
    }
    const auto observed_series = observed.as_series().to(pluss::codem::ScalarType::Float64);
    const auto observed_n = observed_series.numel();
    double mean = nan, stdv = nan, minv = nan, q25 = nan, q50 = nan, q75 = nan, maxv = nan;
    if (observed_n > 0) {
      mean = observed_series.mean().item<double>();
      minv = observed_series.min().item<double>();
      q25 = observed_series.quantile(0.25).host<double>().front();
      q50 = observed_series.quantile(0.50).host<double>().front();
      q75 = observed_series.quantile(0.75).host<double>().front();
      maxv = observed_series.max().item<double>();
      if (observed_n > 1) {
        stdv = observed_series.std(true).item<double>();
      }
    }
    return std::vector<double>{static_cast<double>(observed_n), mean, stdv, minv, q25, q50, q75, maxv};
  };
  std::vector<std::vector<double>> all_stats(picked.size());
  const auto run_column = [&](std::int64_t k) { all_stats[static_cast<std::size_t>(k)] = summarize(src.columns_[picked[static_cast<std::size_t>(k)]]); };
  bool on_cpu = true;  // a column that lives on a device keeps to the calling thread
  for (const auto at : picked) on_cpu = on_cpu && src.columns_[at].as_series().platform() == pluss::codem::Platform::CPU;
  if (on_cpu) {
    pluss::mic::for_each_piece(static_cast<std::int64_t>(picked.size()), static_cast<std::int64_t>(picked.size()) * src.nrows_, src.nrows_, run_column);
  } else {
    for (std::size_t k = 0; k < picked.size(); ++k) run_column(static_cast<std::int64_t>(k));
  }
  for (std::size_t k = 0; k < picked.size(); ++k) {
    out_cols.emplace_back(src.names_[picked[k]], make_f64_shelf(all_stats[k]));
  }

  PLUSS_CHECK(!out_cols.empty(), "DataFrame::describe: no numeric columns to describe");

  auto out = DataFrame(
      std::move(out_cols),
      make_note_shelf({"count", "mean", "std", "min", "25%", "50%", "75%", "max"}));
  return DataFrameView(std::move(out), render, "describe", title());
}

DataFrameView DataFrame::tally(std::int64_t top_n, bool dropnull, bool render) const {
  return tally_impl(impl_ref_().names_, top_n, dropnull, render);
}

DataFrameView DataFrame::tally(pluss::msharp::RangeView::Of<std::string_view> feature_names,
                               std::int64_t top_n,
                               bool dropnull,
                               bool render) const {
  return tally_impl(normalize_name_list(feature_names), top_n, dropnull, render);
}

DataFrameView DataFrame::tally(std::string_view feature_name,
                               std::int64_t top_n,
                               bool dropnull,
                               bool render) const {
  return tally_impl({owned_name(feature_name)}, top_n, dropnull, render);
}

DataFrameView DataFrame::tally_impl(const std::vector<std::string>& feature_names,
                                    std::int64_t top_n,
                                    bool dropnull,
                                    bool render) const {
  PLUSS_CHECK(!feature_names.empty(), "DataFrame::tally: at least one feature is required");
  PLUSS_CHECK(top_n >= 0, "DataFrame::tally: top_n must be >= 0");

  const auto& src = impl_ref_();
  std::vector<std::string> keys;
  keys.reserve(feature_names.size());
  std::unordered_set<std::string> seen_keys;
  seen_keys.reserve(feature_names.size());

  struct KeyInfo {
    std::string name;
    Shelf value_col;
    std::optional<std::vector<bool>> valid;
    Shelf original;  // typed values with their nulls, for the output
  };

  std::vector<KeyInfo> key_infos;
  key_infos.reserve(feature_names.size());
  for (const auto& raw : feature_names) {
    const auto name = owned_name(raw);
    PLUSS_CHECK(!name.empty(), "DataFrame::tally: feature name cannot be empty");
    PLUSS_CHECK(seen_keys.insert(name).second, "DataFrame::tally: duplicate feature '" + name + "'");
    const auto it = src.name_to_idx_.find(name);
    PLUSS_CHECK(it != src.name_to_idx_.end(), "DataFrame::tally: unknown feature '" + name + "'", name, pluss::exception::map_keys(src.name_to_idx_));
    const auto& col = src.columns_[it->second];
    key_infos.push_back({
        name,
        col.has_mask() ? col.clear_mask() : col,
        col.has_mask() ? std::optional<std::vector<bool>>(col.validity_mask()->host<bool>()) : std::nullopt,
        col.clear_labels(),
    });
    keys.push_back(name);
  }

  struct Row {
    std::vector<std::string> key_values;
    std::int64_t count{0};
    std::int64_t first{0};
  };

  std::vector<Row> rows;
  rows.reserve(static_cast<std::size_t>(std::max<std::int64_t>(16, ncases() / 32)));
  std::unordered_map<std::string, std::size_t> index_by_key;
  index_by_key.reserve(rows.capacity());

  // The cases are sorted into groups of equal key cells in one pass over each key column (a missing cell is its own value); the text of a key is
  // then built once for each distinct group, not once for each case.
  std::vector<Shelf> key_columns;
  key_columns.reserve(key_infos.size());
  for (const auto& key_info : key_infos) {
    key_columns.push_back(key_info.original);
  }
  const auto grouped = detail::row_groups_of(key_columns, ncases());
  if (grouped) {
    std::vector<std::int64_t> count(grouped->first_rows.size(), 0);
    for (const auto code : grouped->code) {
      ++count[static_cast<std::size_t>(code)];
    }
    for (std::size_t g = 0; g < count.size(); ++g) {
      const auto first = grouped->first_rows[g];
      std::vector<std::string> key_values;
      key_values.reserve(key_infos.size());
      bool skip = false;
      for (const auto& key_info : key_infos) {
        const bool valid = !key_info.valid.has_value() || (*key_info.valid)[static_cast<std::size_t>(first)];
        if (!valid && dropnull) {
          skip = true;
          break;
        }
        key_values.push_back(valid ? shelf_scalar_string_at(key_info.value_col, first) : std::string("\x1e" "null"));
      }
      if (!skip) {
        rows.push_back(Row{std::move(key_values), count[g], first});
      }
    }
  }
  for (std::int64_t r = 0; !grouped && r < ncases(); ++r) {
    std::vector<std::string> key_values;
    key_values.reserve(key_infos.size());

    bool skip = false;
    for (const auto& key_info : key_infos) {
      const bool valid =
          !key_info.valid.has_value() || (*key_info.valid)[static_cast<std::size_t>(r)];
      if (!valid && dropnull) {
        skip = true;
        break;
      }
      // A null is its own value, never the text "NULL".
      key_values.push_back(valid ? shelf_scalar_string_at(key_info.value_col, r) : std::string("\x1e" "null"));
    }
    if (skip) {
      continue;
    }

    std::string composite;
    for (std::size_t i = 0; i < key_values.size(); ++i) {
      if (i != 0) {
        composite.push_back('\x1f');
      }
      composite += key_values[i];
    }

    const auto [it, inserted] = index_by_key.emplace(composite, rows.size());
    if (inserted) {
      rows.push_back(Row{std::move(key_values), 1, r});
    } else {
      rows[it->second].count += 1;
    }
  }

  // Ties order by the key values themselves: numbers as numbers, everything
  // else by its text; a null comes first.
  std::vector<std::optional<std::vector<double>>> numbers(key_infos.size());
  for (std::size_t k = 0; k < key_infos.size(); ++k) {
    const auto& col = key_infos[k].value_col;
    if (col.kind() == ShelfKind::Series && is_numeric_series_type(col.as_series())) {
      numbers[k] = col.as_series().to(pluss::codem::ScalarType::Float64).items<double>();
    }
  }
  const auto valid_at_row = [&](std::size_t k, std::int64_t r) {
    return !key_infos[k].valid.has_value() || (*key_infos[k].valid)[static_cast<std::size_t>(r)];
  };
  std::sort(rows.begin(), rows.end(), [&](const Row& lhs, const Row& rhs) {
    if (lhs.count != rhs.count) {
      return lhs.count > rhs.count;
    }
    for (std::size_t k = 0; k < key_infos.size(); ++k) {
      const bool lv = valid_at_row(k, lhs.first);
      const bool rv = valid_at_row(k, rhs.first);
      if (lv != rv) {
        return !lv;
      }
      if (!lv) {
        continue;
      }
      if (numbers[k]) {
        const double a = (*numbers[k])[static_cast<std::size_t>(lhs.first)];
        const double b = (*numbers[k])[static_cast<std::size_t>(rhs.first)];
        if (a != b) {
          return a < b;
        }
        continue;
      }
      if (lhs.key_values[k] != rhs.key_values[k]) {
        return lhs.key_values[k] < rhs.key_values[k];
      }
    }
    return false;
  });
  if (top_n > 0 && static_cast<std::size_t>(top_n) < rows.size()) {
    rows.resize(static_cast<std::size_t>(top_n));
  }

  std::vector<std::pair<std::string, Shelf>> out_cols;
  out_cols.reserve(keys.size() + 1);
  // Counted values keep their type and nulls (the first row of each group).
  std::vector<std::int64_t> firsts;
  firsts.reserve(rows.size());
  for (const auto& row : rows) {
    firsts.push_back(row.first);
  }
  for (std::size_t k = 0; k < keys.size(); ++k) {
    out_cols.emplace_back(keys[k], key_infos[k].original.take(firsts));
  }

  std::vector<std::int64_t> counts;
  counts.reserve(rows.size());
  for (const auto& row : rows) {
    counts.push_back(row.count);
  }
  out_cols.emplace_back("count", make_i64_shelf(counts));

  auto out = DataFrame(std::move(out_cols));
  return DataFrameView(std::move(out), render, "tally", title());
}

DataFrameView DataFrame::view(std::int64_t start, std::int64_t stop, bool render) const {
  const auto n = ncases();
  const auto [s, e] = normalize_slice(start, stop, n);

  DataFrame out;
  if (e <= s) {
    out = slice(s, s);
  } else if (s == 0) {
    out = head(e, false);
  } else if (e == n) {
    out = tail(n - s, false);
  } else {
    auto after_start = tail(n - s, false);
    out = after_start.head(e - s, false);
  }

  return DataFrameView(std::move(out), render, "view", title());
}

DataFrame DataFrame::copy() const {
  return *this;
}

namespace {

bool dataframe_scalar_equal_(const Shelf& lhs, const Shelf& rhs, std::int64_t row) {
  return shelf_key_at(lhs, row) == shelf_key_at(rhs, row);
}

// The cells of two columns of one kind compared in place, without writing each cell as text: a floating-point cell equals another when both are
// missing numbers or the values are equal (zero and negative zero are one value, as in shelf_key_at), integers and times by value, text by its
// characters. The answer is the same as comparing the keys; columns of a type not listed here take the key path.
template <class T>
bool dataframe_cells_equal_typed_(const Shelf& lhs, const Shelf& rhs, std::int64_t row) {
  const T a = reinterpret_cast<const T*>(lhs.as_series().raw_data())[row];
  const T b = reinterpret_cast<const T*>(rhs.as_series().raw_data())[row];
  if constexpr (std::is_floating_point_v<T>) {
    if (std::isnan(a) || std::isnan(b)) {
      return std::isnan(a) && std::isnan(b);
    }
  }
  return a == b;
}

bool dataframe_column_cells_equal_(const Shelf& lhs, const Shelf& rhs, std::int64_t row) {
  if (lhs.kind() == ShelfKind::Series && lhs.as_series().scalar_type() == rhs.as_series().scalar_type()) {
    switch (lhs.as_series().scalar_type()) {
      case pluss::codem::ScalarType::Float64:
        return dataframe_cells_equal_typed_<double>(lhs, rhs, row);
      case pluss::codem::ScalarType::Float32:
        return dataframe_cells_equal_typed_<float>(lhs, rhs, row);
      case pluss::codem::ScalarType::Int64:
        return dataframe_cells_equal_typed_<std::int64_t>(lhs, rhs, row);
      case pluss::codem::ScalarType::Int32:
        return dataframe_cells_equal_typed_<std::int32_t>(lhs, rhs, row);
      default:
        break;
    }
  } else if (lhs.kind() == ShelfKind::Note) {
    return lhs.as_note().at(row) == rhs.as_note().at(row);
  }
  return dataframe_scalar_equal_(lhs, rhs, row);
}

bool dataframe_scalar_close_(const Shelf& lhs,
                             const Shelf& rhs,
                             std::int64_t row,
                             double atol,
                             double rtol) {
  const bool lhs_numeric = lhs.kind() == ShelfKind::Series && is_numeric_series_type(lhs.as_series());
  const bool rhs_numeric = rhs.kind() == ShelfKind::Series && is_numeric_series_type(rhs.as_series());
  if (!lhs_numeric || !rhs_numeric) {
    return dataframe_scalar_equal_(lhs, rhs, row);
  }

  double lv = 0.0;
  double rv = 0.0;
  if (!extract_numeric_value(lhs.as_series(), row, lv) || !extract_numeric_value(rhs.as_series(), row, rv)) {
    return false;
  }
  if (std::isnan(lv) || std::isnan(rv)) {
    return std::isnan(lv) && std::isnan(rv);
  }
  if (std::isinf(lv) || std::isinf(rv)) {
    return lv == rv;
  }

  const auto diff = std::fabs(lv - rv);
  const auto scale = std::max(std::fabs(lv), std::fabs(rv));
  return diff <= atol + (rtol * scale);
}

bool dataframe_equals_impl_(const DataFrame& lhs,
                            const DataFrame& rhs,
                            bool tolerant,
                            double atol,
                            double rtol) {
  const auto lhs_labels = lhs.labels().values();
  const auto rhs_labels = rhs.labels().values();

  if (lhs.ncases() != rhs.ncases() || lhs.nfeatures() != rhs.nfeatures()) {
    return false;
  }
  if (lhs.features() != rhs.features()) {
    return false;
  }
  if (lhs_labels.dtype() != rhs_labels.dtype()) {
    return false;
  }

  const int labels_equal = detail::columns_equal(lhs_labels, rhs_labels);
  if (labels_equal == 0) {
    return false;
  }
  for (std::int64_t r = 0; labels_equal < 0 && r < lhs.ncases(); ++r) {
    if (detail::valid_at(lhs_labels, r) != detail::valid_at(rhs_labels, r)) {
      return false;
    }
    if (!detail::valid_at(lhs_labels, r)) {
      continue;
    }
    if (!dataframe_column_cells_equal_(lhs_labels, rhs_labels, r)) {
      return false;
    }
  }

  // The columns do not depend on one another: kinds and lengths are checked first (cheap), then the columns are compared side by side when the cells
  // repay it (common/FanOut.h), number columns before text columns (they settle sooner), and the first difference stops the others.
  struct Pair {
    Shelf lhs;
    Shelf rhs;
  };
  std::vector<Pair> pairs;
  pairs.reserve(lhs.features().size());
  std::int64_t total_cells = 0;
  std::int64_t biggest = 0;
  for (const auto& name : lhs.features()) {
    auto lhs_col = lhs.features(name);
    auto rhs_col = rhs.features(name);
    if (lhs_col.kind() != rhs_col.kind() || lhs_col.size() != rhs_col.size()) {
      return false;
    }
    total_cells += lhs_col.size();
    biggest = std::max<std::int64_t>(biggest, lhs_col.size());
    pairs.push_back({std::move(lhs_col), std::move(rhs_col)});
  }
  std::stable_partition(pairs.begin(), pairs.end(), [](const Pair& pair) { return pair.lhs.kind() == ShelfKind::Series; });

  std::atomic<bool> all_same{true};
  const auto compare_column = [&](std::int64_t k) {
    if (!all_same.load(std::memory_order_relaxed)) {
      return;
    }
    const auto& lhs_col = pairs[static_cast<std::size_t>(k)].lhs;
    const auto& rhs_col = pairs[static_cast<std::size_t>(k)].rhs;
    const int whole = tolerant ? -1 : detail::columns_equal(lhs_col, rhs_col);
    bool same = whole != 0;
    for (std::int64_t r = 0; same && whole < 0 && r < lhs_col.size(); ++r) {
      if (detail::valid_at(lhs_col, r) != detail::valid_at(rhs_col, r)) {
        same = false;
      } else if (detail::valid_at(lhs_col, r)) {
        same = tolerant ? dataframe_scalar_close_(lhs_col, rhs_col, r, atol, rtol) : dataframe_column_cells_equal_(lhs_col, rhs_col, r);
      }
    }
    if (!same) {
      all_same.store(false, std::memory_order_relaxed);
    }
  };
  pluss::mic::for_each_piece(static_cast<std::int64_t>(pairs.size()), total_cells, biggest, compare_column);
  if (!all_same.load()) {
    return false;
  }
  return true;
}

} // namespace

bool DataFrame::equals(const DataFrame& other) const {
  return dataframe_equals_impl_(*this, other, false, 0.0, 0.0);
}

bool DataFrame::equals(const DataFrame& other, double atol, double rtol) const {
  PLUSS_CHECK(atol >= 0.0, "DataFrame::equals(tolerant): atol must be non-negative");
  PLUSS_CHECK(rtol >= 0.0, "DataFrame::equals(tolerant): rtol must be non-negative");
  return dataframe_equals_impl_(*this, other, true, atol, rtol);
}
