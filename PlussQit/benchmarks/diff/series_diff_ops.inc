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

// ---- selection, ordering, scans and shape (params: dim, k, q, n, shift, diag)
#define DIM(p) ((std::int64_t)pd(p, "dim", 0))
OP(where_gt, [](const Ins &i, const Params &) -> Outs { return {i[0].where(i[0].gt(0.0), i[1])}; });
OP(where_scalar, [](const Ins &i, const Params &) -> Outs { return {i[0].where(i[0].gt(0.0), 7.5)}; });
OP(clamp_mm, [](const Ins &i, const Params &p) -> Outs { return {i[0].clamp(pd(p, "lo", -0.5), pd(p, "hi", 0.7))}; });
OP(clamp_min_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].clamp_min(pd(p, "lo", -0.5))}; });
OP(masked_fill_gt, [](const Ins &i, const Params &) -> Outs { return {i[0].masked_fill(i[0].gt(0.0), 9.0)}; });
OP(sort_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].sort(DIM(p))}; });
OP(argsort_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].argsort(DIM(p))}; });
OP(topk_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].topk((std::int64_t)pd(p, "k", 2), DIM(p))}; });
OP(argmax_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].argmax(DIM(p))}; });
OP(argmin_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].argmin(DIM(p))}; });
OP(argmax_all, [](const Ins &i, const Params &) -> Outs { return {i[0].argmax()}; });
OP(argmin_all, [](const Ins &i, const Params &) -> Outs { return {i[0].argmin()}; });
OP(prod_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].prod(DIM(p))}; });
OP(prod_all, [](const Ins &i, const Params &) -> Outs { return {i[0].prod()}; });
OP(sum_all, [](const Ins &i, const Params &) -> Outs { return {i[0].sum()}; });
OP(median_all, [](const Ins &i, const Params &) -> Outs { return {i[0].median()}; });
OP(median_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].median(DIM(p))}; });
OP(nanmedian_all, [](const Ins &i, const Params &) -> Outs { return {i[0].nanmedian()}; });
OP(quantile_q, [](const Ins &i, const Params &p) -> Outs { return {i[0].quantile(pd(p, "q", 0.5))}; });
OP(softmax_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].softmax(DIM(p))}; });
OP(log_softmax_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].log_softmax(DIM(p))}; });
OP(logsumexp_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].logsumexp(DIM(p))}; });
OP(flip_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].flip(DIM(p))}; });
OP(roll_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].roll((std::int64_t)pd(p, "shift", 1), DIM(p))}; });
OP(tril_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].tril((std::int64_t)pd(p, "diag", 0))}; });
OP(triu_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].triu((std::int64_t)pd(p, "diag", 0))}; });
OP(cummax_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].cummax(DIM(p))}; });
OP(cummin_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].cummin(DIM(p))}; });
OP(logcumsumexp_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].logcumsumexp(DIM(p))}; });
OP(diff_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].diff((std::int64_t)pd(p, "n", 1), DIM(p))}; });
OP(count_nonzero_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].count_nonzero(DIM(p))}; });
OP(nansum_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].nansum(DIM(p))}; });
OP(nanmean_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].nanmean(DIM(p))}; });
OP(kthvalue_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].kthvalue((std::int64_t)pd(p, "k", 2), DIM(p))}; });
OP(mode_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].mode(DIM(p))}; });
OP(unique_all, [](const Ins &i, const Params &) -> Outs { return {i[0].unique()}; });
OP(trace_all, [](const Ins &i, const Params &) -> Outs { return {i[0].trace()}; });
OP(diag_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].diag((std::int64_t)pd(p, "diag", 0))}; });

// ---- linear algebra, transforms, shape and index ops
OP(matmul_s, [](const Ins &i, const Params &) -> Outs { return {i[0].matmul(i[1])}; });
OP(dot_s, [](const Ins &i, const Params &) -> Outs { return {i[0].dot(i[1])}; });
OP(outer_s, [](const Ins &i, const Params &) -> Outs { return {i[0].outer(i[1])}; });
OP(tensordot_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].tensordot(i[1], (std::int64_t)pd(p, "dims", 2))}; });
OP(cross_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].cross(i[1], DIM(p))}; });
OP(kron_s, [](const Ins &i, const Params &) -> Outs { return {i[0].kron(i[1])}; });
#define FFT_OP(name) OP(name##_n, [](const Ins &i, const Params &p) -> Outs { return {i[0].name((std::int64_t)pd(p, "n", -1), -1, ps(p, "norm", "backward"))}; })
FFT_OP(fft);
FFT_OP(ifft);
FFT_OP(rfft);
FFT_OP(irfft);
OP(transpose_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].transpose((std::int64_t)pd(p, "d0", 0), (std::int64_t)pd(p, "d1", 1)).contiguous()}; });
OP(permute_s, [](const Ins &i, const Params &) -> Outs {
  if (i[0].dim() == 2) return {i[0].permute({1, 0}).contiguous()};
  return {i[0].permute({2, 0, 1}).contiguous()};
});
OP(flatten_s, [](const Ins &i, const Params &) -> Outs { return {i[0].flatten()}; });
OP(squeeze_s, [](const Ins &i, const Params &) -> Outs { return {i[0].squeeze()}; });
OP(unsqueeze_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].unsqueeze(DIM(p))}; });
OP(select_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].select(DIM(p), (std::int64_t)pd(p, "idx", 0))}; });
OP(repeat_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].repeat({(std::int64_t)pd(p, "a", 1), (std::int64_t)pd(p, "b", 1)})}; });
OP(index_select_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].index_select(DIM(p), i[1])}; });
OP(take_s, [](const Ins &i, const Params &) -> Outs { return {i[0].take(i[1])}; });
OP(gather_d, [](const Ins &i, const Params &p) -> Outs {
  const std::int64_t d = DIM(p);
  Series idx = d == 1 ? i[1] : i[1].remainder(3.0);
  return {i[0].gather(d, idx)};
});

// ---- fused multiply-add, activations, structure, scatter (batch A)
OP(addcmul_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addcmul(i[1], i[2], pd(p, "v", 1.0))}; });
OP(addcdiv_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addcdiv(i[1], i[2], pd(p, "v", 1.0))}; });
OP(addmm_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addmm(i[1], i[2], pd(p, "beta", 1.0), pd(p, "alpha", 1.0))}; });
OP(addmv_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addmv(i[1], i[2], pd(p, "beta", 1.0), pd(p, "alpha", 1.0))}; });
OP(addr_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addr(i[1], i[2], pd(p, "beta", 1.0), pd(p, "alpha", 1.0))}; });
OP(bmm_s, [](const Ins &i, const Params &) -> Outs { return {i[0].bmm(i[1])}; });
OP(baddbmm_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].baddbmm(i[1], i[2], pd(p, "beta", 1.0), pd(p, "alpha", 1.0))}; });
OP(addbmm_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].addbmm(i[1], i[2], pd(p, "beta", 1.0), pd(p, "alpha", 1.0))}; });
OP(lerp_w, [](const Ins &i, const Params &p) -> Outs { return {i[0].lerp(i[1], pd(p, "w", 0.3))}; });
OP(nan_to_num_s, [](const Ins &i, const Params &) -> Outs { return {i[0].nan_to_num(0.0, 1000.0, -1000.0)}; });
OP(logit_eps, [](const Ins &i, const Params &p) -> Outs { return {i[0].logit(pd(p, "eps", 1e-6))}; });
OP(celu_a, [](const Ins &i, const Params &p) -> Outs { return {i[0].celu(pd(p, "a", 1.0))}; });
OP(leaky_relu_a, [](const Ins &i, const Params &p) -> Outs { return {i[0].leaky_relu(pd(p, "a", 0.01))}; });
OP(threshold_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].threshold(pd(p, "th", 0.5), pd(p, "val", -2.0))}; });
OP(hardshrink_l, [](const Ins &i, const Params &p) -> Outs { return {i[0].hardshrink(pd(p, "l", 0.5))}; });
OP(clamp_max_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].clamp_max(pd(p, "hi", 0.5))}; });
OP(diag_embed_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].diag_embed((std::int64_t)pd(p, "diag", 0))}; });
OP(diagflat_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].diagflat((std::int64_t)pd(p, "diag", 0))}; });
OP(diagonal_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].diagonal((std::int64_t)pd(p, "diag", 0))}; });
OP(dist_p, [](const Ins &i, const Params &p) -> Outs { return {i[0].dist(i[1], pd(p, "p", 2.0))}; });
OP(ediff1d_s, [](const Ins &i, const Params &) -> Outs { return {i[0].ediff1d()}; });
OP(fliplr_s, [](const Ins &i, const Params &) -> Outs { return {i[0].fliplr()}; });
OP(flipud_s, [](const Ins &i, const Params &) -> Outs { return {i[0].flipud()}; });
OP(inner_s, [](const Ins &i, const Params &) -> Outs { return {i[0].inner(i[1])}; });
OP(isclose_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].isclose(i[1], pd(p, "rtol", 1e-5), pd(p, "atol", 1e-8))}; });
OP(ldexp_s, [](const Ins &i, const Params &) -> Outs { return {i[0].ldexp(i[1])}; });
OP(moveaxis_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].moveaxis((std::int64_t)pd(p, "src", 0), (std::int64_t)pd(p, "dst", -1)).contiguous()}; });
OP(swapaxes_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].swapaxes((std::int64_t)pd(p, "a", 0), (std::int64_t)pd(p, "b", 1)).contiguous()}; });
OP(t_s, [](const Ins &i, const Params &) -> Outs { return {i[0].t().contiguous()}; });
OP(ravel_s, [](const Ins &i, const Params &) -> Outs { return {i[0].ravel()}; });
OP(narrow_copy_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].narrow_copy(DIM(p), (std::int64_t)pd(p, "start", 0), (std::int64_t)pd(p, "len", 1))}; });
OP(nonzero_s, [](const Ins &i, const Params &) -> Outs { return {i[0].nonzero()}; });
OP(masked_select_gt, [](const Ins &i, const Params &) -> Outs { return {i[0].masked_select(i[0].gt(0.0))}; });
OP(polygamma_n, [](const Ins &i, const Params &p) -> Outs { return {i[0].polygamma((std::int64_t)pd(p, "n", 1))}; });
OP(renorm_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].renorm(pd(p, "p", 2.0), DIM(p), pd(p, "maxnorm", 1.0))}; });
OP(repeat_interleave_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].repeat_interleave((std::int64_t)pd(p, "r", 2), DIM(p))}; });
OP(rot90_k, [](const Ins &i, const Params &p) -> Outs { return {i[0].rot90((std::int64_t)pd(p, "k", 1))}; });
OP(take_along_dim_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].take_along_dim(i[1], DIM(p))}; });
OP(unfold_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].unfold(DIM(p), (std::int64_t)pd(p, "size", 2), (std::int64_t)pd(p, "step", 1)).contiguous()}; });
OP(zeta_s, [](const Ins &i, const Params &) -> Outs { return {i[0].zeta(i[1])}; });
OP(bincount_s, [](const Ins &i, const Params &p) -> Outs { return {i[0].bincount((std::int64_t)pd(p, "minlength", 0))}; });
OP(cov_c, [](const Ins &i, const Params &p) -> Outs { return {i[0].cov((std::int64_t)pd(p, "c", 1))}; });
OP(corrcoef_s, [](const Ins &i, const Params &) -> Outs { return {i[0].corrcoef()}; });
OP(nanquantile_q, [](const Ins &i, const Params &p) -> Outs { return {i[0].nanquantile(pd(p, "q", 0.5))}; });
OP(index_add_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].index_add(DIM(p), i[1], i[2], pd(p, "alpha", 1.0))}; });
OP(index_fill_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].index_fill(DIM(p), i[1], 5.0)}; });
OP(index_copy_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].index_copy(DIM(p), i[1], i[2])}; });
OP(select_scatter_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].select_scatter(i[1], DIM(p), (std::int64_t)pd(p, "idx", 0))}; });
OP(slice_scatter_d, [](const Ins &i, const Params &p) -> Outs { return {i[0].slice_scatter(i[1], DIM(p), (std::int64_t)pd(p, "start", 0), (std::int64_t)pd(p, "end", 2))}; });
OP(erfcinv_s, [](const Ins &i, const Params &) -> Outs { return {i[0].erfcinv()}; });
OP(mvlgamma_p, [](const Ins &i, const Params &p) -> Outs { return {i[0].mvlgamma((std::int64_t)pd(p, "p", 2))}; });
OP(broadcast_to_s, [](const Ins &i, const Params &) -> Outs { return {i[0].broadcast_to({2, 3, 4}).contiguous()}; });
OP(max_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].max(DIM(p))}; });
OP(min_dim, [](const Ins &i, const Params &p) -> Outs { return {i[0].min(DIM(p))}; });
OP(max_all, [](const Ins &i, const Params &) -> Outs { return {i[0].max()}; });
OP(min_all, [](const Ins &i, const Params &) -> Outs { return {i[0].min()}; });
OP(bitwise_left_shift_s, [](const Ins &i, const Params &) -> Outs { return {i[0].bitwise_left_shift(i[1])}; });
OP(is_prime_s, [](const Ins &i, const Params &) -> Outs { return {i[0].is_prime()}; });
OP(beta_s, [](const Ins &i, const Params &) -> Outs { return {i[0].beta(i[1])}; });
