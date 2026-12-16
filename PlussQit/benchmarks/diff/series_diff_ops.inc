// Registry of Series operations under test. Keys are the names the Python driver uses (torch names).
// ---- unary elementwise
UNARY(abs); UNARY(acos); UNARY(acosh); UNARY(asin); UNARY(asinh); UNARY(atan); UNARY(atanh); UNARY(ceil); UNARY(cos); UNARY(cosh);
UNARY(deg2rad); UNARY(digamma); UNARY(erf); UNARY(erfc); UNARY(erfinv); UNARY(exp); UNARY(exp2); UNARY(expm1); UNARY(floor);
UNARY(frac); UNARY(i0); UNARY(lgamma); UNARY(log); UNARY(log10); UNARY(log1p); UNARY(log2); UNARY(neg); UNARY(rad2deg);
UNARY(reciprocal); UNARY(round); UNARY(rsqrt); UNARY(sgn); UNARY(sigmoid); UNARY(sign); UNARY(signbit); UNARY(sin); UNARY(sinc);
UNARY(sinh); UNARY(sqrt); UNARY(square); UNARY(tan); UNARY(tanh); UNARY(trunc); UNARY(positive); UNARY(isnan); UNARY(isinf);
UNARY(isfinite); UNARY(isneginf); UNARY(isposinf); UNARY(isreal); UNARY(logical_not); UNARY(angle); UNARY(relu); UNARY(cbrt);
UNARY(bitwise_not); UNARY(conj); UNARY(real); UNARY(imag); UNARY(gelu); UNARY(silu); UNARY(mish); UNARY(selu); UNARY(hardswish);
UNARY(hardsigmoid); UNARY(softplus);
// ---- binary elementwise (tensor, tensor)
BINARY(add); BINARY(sub); BINARY(mul); BINARY(div); BINARY(floor_divide); BINARY(remainder); BINARY(fmod); BINARY(pow);
BINARY(atan2); BINARY(hypot); BINARY(maximum); BINARY(minimum); BINARY(fmax); BINARY(fmin); BINARY(copysign); BINARY(logaddexp);
BINARY(logaddexp2); BINARY(xlogy); BINARY(heaviside); BINARY(nextafter); BINARY(ldexp); BINARY(float_power); BINARY(eq); BINARY(ne);
BINARY(lt); BINARY(le); BINARY(gt); BINARY(ge); BINARY(logical_and); BINARY(logical_or); BINARY(logical_xor); BINARY(bitwise_and);
BINARY(bitwise_or); BINARY(bitwise_xor); BINARY(gcd); BINARY(lcm); BINARY(igamma); BINARY(igammac);
// ---- binary with a scalar right-hand side
BINARY_S(add); BINARY_S(sub); BINARY_S(mul); BINARY_S(div); BINARY_S(pow); BINARY_S(remainder); BINARY_S(fmod); BINARY_S(floor_divide);
BINARY_S(eq); BINARY_S(ne); BINARY_S(lt); BINARY_S(le); BINARY_S(gt); BINARY_S(ge); BINARY_S(maximum); BINARY_S(minimum);

// ---- reductions along one dimension: params dim, keep
#define RED_DK(name) OP(name##_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].name((std::int64_t)pd(p, "dim", 0), pd(p, "keep", 0) != 0)}; })
RED_DK(sum);
RED_DK(mean);
RED_DK(amax);
RED_DK(amin);
RED_DK(all);
RED_DK(any);
RED_DK(cumsum);
RED_DK(cumprod);
OP(var_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].var((std::int64_t)pd(p, "dim", 0), pd(p, "unbiased", 1) != 0, pd(p, "keep", 0) != 0)}; });
OP(std_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].std((std::int64_t)pd(p, "dim", 0), pd(p, "unbiased", 1) != 0, pd(p, "keep", 0) != 0)}; });
OP(norm_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].norm(pd(p, "p", 2), (std::int64_t)pd(p, "dim", 0), pd(p, "keep", 0) != 0)}; });
OP(mean_all, [](const Ins &i, const Params &) -> Outs { return {i[0].mean()}; });
OP(var_all, [](const Ins &i, const Params &p) -> Outs { return {i[0].var(pd(p, "unbiased", 1) != 0)}; });
OP(std_all, [](const Ins &i, const Params &p) -> Outs { return {i[0].std(pd(p, "unbiased", 1) != 0)}; });
