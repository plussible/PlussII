// Family "elementwise": arithmetic, reflected arithmetic, comparison, logical and mathematical calls on Shelf and DataFrame.
// Included inside main() of bench.cpp, where a, b, k, df and ab are already defined.
if (want("elementwise")) {
  const DataFrame ab2 = df.features({"a", "b"});
  const Shelf m1 = b.gt(0.0), m2 = b.lt(20.0);
  const DataFrame fm1 = ab2.gt(0.0), fm2 = ab2.lt(20.0);

  // ---- Shelf, scalar operand
  SOP("add__scalar", a.add(2.5));       SOP("sub__scalar", a.sub(2.5));
  SOP("mul__scalar", a.mul(2.5));       SOP("div__scalar", a.div(2.5));
  SOP("truediv__scalar", a.truediv(2.5)); SOP("floordiv__scalar", a.floordiv(2.5));
  SOP("mod__scalar", a.mod(2.5));       SOP("pow__scalar", a.pow(2.0));
  SOP("radd__scalar", a.radd(2.5));     SOP("rsub__scalar", a.rsub(2.5));
  SOP("rmul__scalar", a.rmul(2.5));     SOP("rdiv__scalar", a.rdiv(2.5));
  SOP("rtruediv__scalar", a.rtruediv(2.5)); SOP("rfloordiv__scalar", a.rfloordiv(2.5));
  SOP("rmod__scalar", a.rmod(2.5));     SOP("rpow__scalar", a.rpow(1.01));
  // ---- Shelf, shelf operand
  SOP("add__shelf", a.add(b));          SOP("sub__shelf", a.sub(b));
  SOP("mul__shelf", a.mul(b));          SOP("div__shelf", a.div(b));
  SOP("truediv__shelf", a.truediv(b));  SOP("floordiv__shelf", a.floordiv(b));
  SOP("mod__shelf", a.mod(b));          SOP("pow__shelf", b.abs().pow(a.abs().div(100.0)));
  // ---- Shelf comparison, on the column without missing values
  SOP("eq__scalar", b.eq(3.0));         SOP("ne__scalar", b.ne(3.0));
  SOP("lt__scalar", b.lt(10.0));        SOP("le__scalar", b.le(10.0));
  SOP("gt__scalar", b.gt(10.0));        SOP("ge__scalar", b.ge(10.0));
  SOP("compare__scalar", b.compare(10.0, pluss::table::ShelfBinaryCompareOp::Ne));
  SOP("lt__shelf", b.lt(b.add(1.0)));   SOP("ge__shelf", b.ge(b.add(1.0)));
  SOP("eq__shelf", b.eq(b));            SOP("ne__shelf", b.ne(b));
  SOP("le__shelf", b.le(b));            SOP("gt__shelf", b.gt(b));
  // ---- Shelf comparison on the column that holds missing values
  SOP("lt__missing", a.lt(10.0));       SOP("eq__missing", a.eq(a));
  SOP("ne__missing", a.ne(a));
  // ---- Shelf logical
  SOP("land__shelf", m1.land(m2));      SOP("lor__shelf", m1.lor(m2));
  SOP("lxor__shelf", m1.lxor(m2));      SOP("rand__shelf", m1.rand(m2));
  SOP("ror__shelf", m1.ror(m2));        SOP("rxor__shelf", m1.rxor(m2));
  // ---- Shelf mathematical
  SOP("abs__plain", a.abs());           SOP("exp__plain", a.exp());
  SOP("log__plain", a.log());           SOP("clip__plain", a.clip(-50.0, 50.0));
  SOP("round__zero", a.round());        SOP("round__two", a.round(2));
  SOP("round__negative", a.round(-1));  SOP("between__open", b.between(-10.0, 10.0));
  SOP("between__closed", b.between(-10.0, 10.0, true));

  // ---- DataFrame, scalar operand
  FOP("add__scalar", ab2.add(2.5));     FOP("sub__scalar", ab2.sub(2.5));
  FOP("mul__scalar", ab2.mul(2.5));     FOP("div__scalar", ab2.div(2.5));
  FOP("truediv__scalar", ab2.truediv(2.5)); FOP("floordiv__scalar", ab2.floordiv(2.5));
  FOP("mod__scalar", ab2.mod(2.5));     FOP("pow__scalar", ab2.pow(2.0));
  FOP("radd__scalar", ab2.radd(2.5));   FOP("rsub__scalar", ab2.rsub(2.5));
  FOP("rmul__scalar", ab2.rmul(2.5));   FOP("rdiv__scalar", ab2.rdiv(2.5));
  FOP("rtruediv__scalar", ab2.rtruediv(2.5)); FOP("rfloordiv__scalar", ab2.rfloordiv(2.5));
  FOP("rmod__scalar", ab2.rmod(2.5));   FOP("rpow__scalar", ab2.rpow(1.01));
  // ---- DataFrame, frame operand
  FOP("add__frame", ab2.add(ab2));      FOP("sub__frame", ab2.sub(ab2));
  FOP("mul__frame", ab2.mul(ab2));      FOP("div__frame", ab2.div(ab2));
  // ---- DataFrame comparison
  FOP("eq__scalar", ab2.eq(3.0));       FOP("ne__scalar", ab2.ne(3.0));
  FOP("lt__scalar", ab2.lt(10.0));      FOP("le__scalar", ab2.le(10.0));
  FOP("gt__scalar", ab2.gt(10.0));      FOP("ge__scalar", ab2.ge(10.0));
  FOP("lt__nonstrict", ab2.lt(10.0, false)); FOP("gt__nonstrict", ab2.gt(10.0, false));
  FOP("compare__scalar", ab2.compare(10.0));
  // ---- DataFrame logical
  FOP("land__frame", fm1.land(fm2));    FOP("lor__frame", fm1.lor(fm2));
  FOP("lxor__frame", fm1.lxor(fm2));    FOP("rand__frame", fm1.rand(fm2));
  FOP("ror__frame", fm1.ror(fm2));      FOP("rxor__frame", fm1.rxor(fm2));
  // ---- DataFrame mathematical
  FOP("abs__plain", ab2.abs());         FOP("exp__plain", ab2.exp());
  FOP("log__plain", ab2.log());         FOP("clip__plain", ab2.clip(-50.0, 50.0));
  FOP("round__zero", ab2.round());      FOP("round__two", ab2.round(2));
}
