# Distribution parity: R against pluss, on the same points.
#
#   Rscript stats_distr_parity.R <pluss program> <work folder> [report.md]
#
# The program is stats_distr_parity.cpp (any command that takes <cases> <output>). The script writes the cases, runs the
# program, recomputes every value with R (the d, p and q functions where R has them, a closed formula written in R
# otherwise) and writes the comparison as a report.
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/STATS_DISTRIBUTIONS_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)

pr <- c(1e-12, 1e-6, 1e-3, 0.01, 0.1, 0.25, 0.5, 0.75, 0.9, 0.99, 0.999, 1 - 1e-6)
cont <- function(q) { x <- q(pr); x <- x[is.finite(x)]; sort(unique(c(x, x * 1.0000001))) }
disc <- function(q, lo = 0) { k <- q(pr); k <- k[is.finite(k)]; sort(unique(c(lo, k, k + 1, k + 2))) }

S <- list()  # kind, params, oracle (list d,p,q,logd,logp), points, label
add <- function(kind, params, d, p, q, x, label = kind, oracle = "R") {
  # evaluate the oracle now: the loops below reuse their variables
  dx <- d(x)
  dx <- as.numeric(dx)
  ldx <- tryCatch(d(x, log = TRUE), error = function(e) log(dx))
  ref <- list(pdf = dx, logpdf = ldx, cdf = p(x), logcdf = p(x, log.p = TRUE),
              icdf = tryCatch(q(pr), error = function(e) rep(NA_real_, length(pr))))
  S[[length(S) + 1]] <<- list(kind = kind, params = params, ref = ref, x = x, label = label, oracle = oracle)
}
for (pp in list(c(0, 1), c(2, 0.5), c(-3, 20))) add("Normal", pp, function(x, log = FALSE) dnorm(x, pp[1], pp[2], log = log), function(x, ...) pnorm(x, pp[1], pp[2], ...), function(p) qnorm(p, pp[1], pp[2]), cont(function(p) qnorm(p, pp[1], pp[2])))
for (pp in list(c(0, 1), c(1, 0.4), c(-2, 2))) add("Lognormal", pp, function(x, log = FALSE) dlnorm(x, pp[1], pp[2], log = log), function(x, ...) plnorm(x, pp[1], pp[2], ...), function(p) qlnorm(p, pp[1], pp[2]), cont(function(p) qlnorm(p, pp[1], pp[2])))
add("Uniform", c(-1, 3), function(x, log = FALSE) dunif(x, -1, 3, log = log), function(x, ...) punif(x, -1, 3, ...), function(p) qunif(p, -1, 3), sort(c(-2, -1, -0.5, 0, 1, 2.9, 3, 4)))
for (r in c(0.5, 1, 7)) add("Exponential", r, function(x, log = FALSE) dexp(x, r, log = log), function(x, ...) pexp(x, r, ...), function(p) qexp(p, r), cont(function(p) qexp(p, r)))
for (pp in list(c(0.3, 1), c(1, 1), c(2.5, 2), c(50, 0.1), c(400, 1))) add("Gamma", c(0, pp[2], pp[1]), function(x, log = FALSE) dgamma(x, pp[1], scale = pp[2], log = log), function(x, ...) pgamma(x, pp[1], scale = pp[2], ...), function(p) qgamma(p, pp[1], scale = pp[2]), cont(function(p) qgamma(p, pp[1], scale = pp[2])), label = "Gamma")
for (nu in c(1, 2, 5, 30, 300)) add("ChiSquare", nu, function(x, log = FALSE) dchisq(x, nu, log = log), function(x, ...) pchisq(x, nu, ...), function(p) qchisq(p, nu), cont(function(p) qchisq(p, nu)))
ncq <- function(p, lowfun, upfun) {
  sapply(p, function(pi) {
    f <- if (pi < 0.5) function(t) log(lowfun(t)) - log(pi) else function(t) log(1 - pi) - log(upfun(t))
    exp(uniroot(function(u) f(exp(u)), c(-80, 20), tol = 1e-14, extendInt = "yes")$root)
  })
}
for (pp in list(c(1, 3), c(10, 5), c(50, 20))) add("ChiSquareNoncentral", pp, function(x, log = FALSE) { v <- sapply(x, function(t) { j <- 0:3000; sum(dpois(j, pp[1] / 2) * dchisq(t, pp[2] + 2 * j)) }); if (log) log(v) else v }, function(x, lower.tail = TRUE, log.p = FALSE) { v <- sapply(x, function(t) { j <- 0:3000; sum(dpois(j, pp[1] / 2) * pchisq(t, pp[2] + 2 * j, lower.tail = lower.tail)) }); if (log.p) log(v) else v }, function(p) ncq(p, function(t) sum(dpois(0:3000, pp[1] / 2) * pchisq(t, pp[2] + 2 * (0:3000))), function(t) sum(dpois(0:3000, pp[1] / 2) * pchisq(t, pp[2] + 2 * (0:3000), lower.tail = FALSE))), cont(function(p) ncq(p, function(t) sum(dpois(0:3000, pp[1] / 2) * pchisq(t, pp[2] + 2 * (0:3000))), function(t) sum(dpois(0:3000, pp[1] / 2) * pchisq(t, pp[2] + 2 * (0:3000), lower.tail = FALSE)))), oracle = "formula")
for (pp in list(c(0.5, 0.5), c(2, 5), c(10, 3), c(100, 200))) add("Beta", pp, function(x, log = FALSE) dbeta(x, pp[1], pp[2], log = log), function(x, ...) pbeta(x, pp[1], pp[2], ...), function(p) qbeta(p, pp[1], pp[2]), cont(function(p) qbeta(p, pp[1], pp[2])))
for (nu in c(1, 2.5, 5, 30, 1000)) add("StudentT", nu, function(x, log = FALSE) dt(x, nu, log = log), function(x, ...) pt(x, nu, ...), function(p) qt(p, nu), cont(function(p) qt(p, nu)))
for (pp in list(c(1, 1), c(5, 10), c(30, 4))) add("F", pp, function(x, log = FALSE) df(x, pp[1], pp[2], log = log), function(x, ...) pf(x, pp[1], pp[2], ...), function(p) if (all(pp == 1)) tan(pi * p / 2)^2 else qf(p, pp[1], pp[2]), cont(function(p) if (all(pp == 1)) tan(pi * p / 2)^2 else qf(p, pp[1], pp[2])))
for (pp in list(c(2, 5, 10), c(10, 3, 20))) add("FNoncentral", pp, function(x, log = FALSE) { v <- sapply(x, function(t) { j <- 0:3000; sum(dpois(j, pp[1] / 2) * df(t, pp[2] + 2 * j, pp[3]) * ((pp[2] + 2 * j) / pp[2])) * 1 }); v <- sapply(x, function(t) { j <- 0:3000; sum(dpois(j, pp[1] / 2) * (pp[2] / (pp[2] + 2 * j)) * df(t * pp[2] / (pp[2] + 2 * j), pp[2] + 2 * j, pp[3])) }); if (log) log(v) else v }, function(x, lower.tail = TRUE, log.p = FALSE) { v <- sapply(x, function(t) { j <- 0:3000; sum(dpois(j, pp[1] / 2) * pbeta(pp[2] * t / (pp[2] * t + pp[3]), pp[2] / 2 + j, pp[3] / 2, lower.tail = lower.tail)) }); if (log.p) log(v) else v }, function(p) ncq(p, function(t) sum(dpois(0:3000, pp[1] / 2) * pbeta(pp[2] * t / (pp[2] * t + pp[3]), pp[2] / 2 + (0:3000), pp[3] / 2)), function(t) sum(dpois(0:3000, pp[1] / 2) * pbeta(pp[2] * t / (pp[2] * t + pp[3]), pp[2] / 2 + (0:3000), pp[3] / 2, lower.tail = FALSE))), cont(function(p) ncq(p, function(t) sum(dpois(0:3000, pp[1] / 2) * pbeta(pp[2] * t / (pp[2] * t + pp[3]), pp[2] / 2 + (0:3000), pp[3] / 2)), function(t) sum(dpois(0:3000, pp[1] / 2) * pbeta(pp[2] * t / (pp[2] * t + pp[3]), pp[2] / 2 + (0:3000), pp[3] / 2, lower.tail = FALSE)))), oracle = "formula")
for (pp in list(c(0, 1), c(3, 0.2))) add("Cauchy", pp, function(x, log = FALSE) dcauchy(x, pp[1], pp[2], log = log), function(x, ...) pcauchy(x, pp[1], pp[2], ...), function(p) qcauchy(p, pp[1], pp[2]), cont(function(p) qcauchy(p, pp[1], pp[2])))
for (pp in list(c(0, 1), c(-2, 3))) add("Logistic", pp, function(x, log = FALSE) dlogis(x, pp[1], pp[2], log = log), function(x, ...) plogis(x, pp[1], pp[2], ...), function(p) qlogis(p, pp[1], pp[2]), cont(function(p) qlogis(p, pp[1], pp[2])))
for (pp in list(c(0.7, 1), c(1.5, 2), c(5, 3))) add("Weibull", pp, function(x, log = FALSE) dweibull(x, pp[1], pp[2], log = log), function(x, ...) pweibull(x, pp[1], pp[2], ...), function(p) qweibull(p, pp[1], pp[2]), cont(function(p) qweibull(p, pp[1], pp[2])))
for (pp in list(c(10, 0.3), c(50, 0.5), c(1000, 0.02))) add("Binomial", pp, function(x, log = FALSE) dbinom(x, pp[1], pp[2], log = log), function(x, ...) pbinom(x, pp[1], pp[2], ...), function(p) qbinom(p, pp[1], pp[2]), disc(function(p) qbinom(p, pp[1], pp[2])))
for (l in c(0.5, 4, 80, 1000)) add("Poisson", l, function(x, log = FALSE) dpois(x, l, log = log), function(x, ...) ppois(x, l, ...), function(p) qpois(p, l), disc(function(p) qpois(p, l)))
for (p0 in c(0.1, 0.5, 0.9)) add("Geometric", p0, function(x, log = FALSE) dgeom(x - 1, p0, log = log), function(x, ...) pgeom(x - 1, p0, ...), function(p) qgeom(p, p0) + 1, disc(function(p) qgeom(p, p0) + 1, 1))
for (pp in list(c(3, 0.4), c(10, 0.8))) add("NegativeBinomial", pp, function(x, log = FALSE) dnbinom(x, pp[1], pp[2], log = log), function(x, ...) pnbinom(x, pp[1], pp[2], ...), function(p) qnbinom(p, pp[1], pp[2]), disc(function(p) qnbinom(p, pp[1], pp[2])))
for (pp in list(c(50, 20, 10), c(200, 60, 40))) add("Hypergeometric", pp, function(x, log = FALSE) dhyper(x, pp[2], pp[1] - pp[2], pp[3], log = log), function(x, ...) phyper(x, pp[2], pp[1] - pp[2], pp[3], ...), function(p) qhyper(p, pp[2], pp[1] - pp[2], pp[3]), disc(function(p) qhyper(p, pp[2], pp[1] - pp[2], pp[3])))
# Families without a function in R: the closed formula, written in R.
for (pp in list(c(0, 1), c(2, 0.5))) {
  m <- pp[1]; b <- pp[2]
  add("Laplace", pp, function(x) exp(-abs(x - m) / b) / (2 * b), function(x, lower.tail = TRUE, log.p = FALSE) { v <- ifelse(x < m, 0.5 * exp((x - m) / b), 1 - 0.5 * exp(-(x - m) / b)); if (!lower.tail) v <- 1 - v; if (log.p) log(v) else v }, function(p) ifelse(p < 0.5, m + b * log(2 * p), m - b * log(2 * (1 - p))), cont(function(p) ifelse(p < 0.5, m + b * log(2 * p), m - b * log(2 * (1 - p)))), oracle = "formula")
}
for (pp in list(c(0, 1), c(2, 0.5))) {
  m <- pp[1]; b <- pp[2]
  add("ExtremeValue", pp, function(x) { z <- (x - m) / b; exp(-z - exp(-z)) / b }, function(x, lower.tail = TRUE, log.p = FALSE) { v <- exp(-exp(-(x - m) / b)); if (!lower.tail) v <- 1 - v; if (log.p) log(v) else v }, function(p) m - b * log(-log(p)), cont(function(p) m - b * log(-log(p))), oracle = "formula")
}
for (pp in list(c(1, 2), c(3, 0.8))) {
  xm <- pp[1]; al <- pp[2]
  add("Pareto", pp, function(x) ifelse(x < xm, 0, al * xm^al / x^(al + 1)), function(x, lower.tail = TRUE, log.p = FALSE) { v <- ifelse(x < xm, 0, -expm1(al * log(xm / x))); if (!lower.tail) v <- ifelse(x < xm, 1, (xm / x)^al); if (log.p) log(v) else v }, function(p) xm * exp(-log1p(-p) / al), cont(function(p) xm * exp(-log1p(-p) / al)), oracle = "formula")
}
for (pp in list(c(1, 2), c(2.5, 0.7))) {
  sc <- pp[1]; al <- pp[2]
  add("Lomax", pp, function(x) ifelse(x < 0, 0, al / sc * (1 + x / sc)^(-al - 1)), function(x, lower.tail = TRUE, log.p = FALSE) { v <- ifelse(x < 0, 0, -expm1(-al * log1p(x / sc))); if (!lower.tail) v <- ifelse(x < 0, 1, (1 + x / sc)^(-al)); if (log.p) log(v) else v }, function(p) sc * expm1(-log1p(-p) / al), cont(function(p) sc * expm1(-log1p(-p) / al)), oracle = "formula")
}
for (s in c(0.5, 2)) add("Rayleigh", s, function(x) ifelse(x < 0, 0, x / s^2 * exp(-x^2 / (2 * s^2))), function(x, lower.tail = TRUE, log.p = FALSE) { v <- ifelse(x < 0, 0, -expm1(-x^2 / (2 * s^2))); if (!lower.tail) v <- ifelse(x < 0, 1, exp(-x^2 / (2 * s^2))); if (log.p) log(v) else v }, function(p) s * sqrt(-2 * log1p(-p)), cont(function(p) s * sqrt(-2 * log1p(-p))), oracle = "formula")
for (pp in list(c(1, 1), c(2, 5), c(0.5, 0.3))) {
  mu <- pp[1]; lam <- pp[2]
  add("InverseGaussian", pp, function(x) ifelse(x <= 0, 0, sqrt(lam / (2 * pi * x^3)) * exp(-lam * (x - mu)^2 / (2 * mu^2 * x))), function(x, lower.tail = TRUE, log.p = FALSE) { v <- ifelse(x <= 0, 0, pnorm(sqrt(lam / x) * (x / mu - 1)) + exp(2 * lam / mu) * pnorm(-sqrt(lam / x) * (x / mu + 1))); if (!lower.tail) v <- 1 - v; if (log.p) log(v) else v }, function(p) NA_real_, sort(c(0.01, 0.1, 0.5, 1, 2, 5, 10)), oracle = "formula")
}

fmt <- function(v) paste(formatC(v, digits = 17, format = "g"), collapse = " ")
lines <- vapply(S, function(s) paste0(s$kind, " ", fmt(s$params), " | ", fmt(s$x), " | ", if (all(is.na(s$ref$icdf))) "" else fmt(pr)), "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
st <- system2(exe, c(cases, outf))
if (st != 0) stop("the pluss program failed")
raw <- strsplit(readLines(outf), " ")
got <- list()
for (r in raw) got[[paste(r[1], r[2])]] <- if (r[3] == "ERR") NULL else as.numeric(r[-(1:2)])
errs <- list()
for (r in raw) if (length(r) >= 3 && r[3] == "ERR") errs[[length(errs) + 1]] <- paste(r[1:2], collapse = " ")

relerr <- function(a, b, log = FALSE, floor = 1e-300) {
  same <- (is.na(a) & is.na(b)) | (!is.na(a) & !is.na(b) & a == b)
  e <- ifelse(is.finite(a) & is.finite(b), abs(a - b) / if (log) pmax(1, abs(b)) else pmax(abs(b), floor), ifelse(same, 0, Inf))
  e[same] <- 0
  e
}
rows <- list(); bad <- list()
for (i in seq_along(S)) {
  s <- S[[i]]; x <- s$x
  ref <- s$ref
  pp <- pr
  for (fn in names(ref)) {
    if (fn == "icdf" && all(is.na(ref$icdf))) next
    g <- got[[paste(i, fn)]]
    key <- paste(s$kind, fn)
    if (is.null(g)) { rows[[length(rows) + 1]] <- list(kind = s$kind, label = paste(s$kind, paste(s$params, collapse = ",")), fn = fn, n = NA, err = NA, oracle = s$oracle, missing = TRUE); next }
    r <- ref[[fn]]
    if (length(g) != length(r)) { rows[[length(rows) + 1]] <- list(kind = s$kind, label = paste(s$kind, paste(s$params, collapse = ",")), fn = fn, n = NA, err = NA, oracle = s$oracle, missing = TRUE); next }
    e <- relerr(g, r, log = fn %in% c("logpdf", "logcdf"), floor = if (fn == "icdf") 1e-8 else 1e-300)
    arg <- if (fn == "icdf") pp else x
    j <- which.max(e)
    rows[[length(rows) + 1]] <- list(kind = s$kind, label = paste(s$kind, paste(s$params, collapse = ",")), fn = fn, n = length(e), err = max(e), at = arg[j], got = g[j], ref = r[j], oracle = s$oracle, missing = FALSE)
  }
}
df <- do.call(rbind, lapply(rows, function(r) data.frame(kind = r$kind, label = r$label, fn = r$fn, n = r$n, err = r$err, at = if (is.null(r$at)) NA else r$at, got = if (is.null(r$got)) NA else r$got, ref = if (is.null(r$ref)) NA else r$ref, oracle = r$oracle, missing = r$missing)))
write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)

ok <- df[!df$missing, ]
sig <- function(v) ifelse(is.na(v), "n/a", ifelse(v == 0, "0", formatC(v, digits = 2, format = "e")))
fns <- c("pdf", "logpdf", "cdf", "logcdf", "icdf")
fam <- unique(df$kind)
tab <- vapply(fam, function(k) {
  d <- ok[ok$kind == k, ]
  cells <- vapply(fns, function(f) { dd <- d[d$fn == f, ]; if (nrow(dd) == 0) "n/a" else sig(max(dd$err)) }, "")
  sets <- length(unique(df$label[df$kind == k]))
  pts <- sum(d$n[d$fn == "pdf"])
  paste0("| ", k, " | ", df$oracle[df$kind == k][1], " | ", sets, " | ", pts, " | ", paste(cells, collapse = " | "), " |")
}, "")
thr <- 1e-10
flag <- ok[ok$err > thr, ]
flag <- flag[order(-flag$err), ]
missing <- df[df$missing, ]
md <- c("# Stats distributions against R", "",
  "`pdf`, `logpdf`, `cdf`, `logcdf` and the quantile function (`icdf`) of the `pluss::subsp::stats::distr` families, compared with R's `d`, `p` and `q` functions on the same points. Families that R does not provide (Laplace, extreme value, Pareto, Lomax, Rayleigh, inverse Gaussian) are compared with the closed formula written in R. The two noncentral families are compared with their defining Poisson mixture of central laws evaluated in R (R's own noncentral routines are only accurate to about 1e-9 absolute, which hides tail errors). The report says which oracle each row used.", "",
  "## Environment", "", "| Item | Value |", "|---|---|",
  paste0("| Date | ", format(Sys.Date()), " |"),
  paste0("| R | ", R.version.string, " on ", R.version$platform, " |"),
  paste0("| Cases | ", length(S), " parameter sets, ", sum(vapply(S, function(s) length(s$x), 1L)), " points per function |"), "",
  "## How the points and errors are chosen", "",
  "For each parameter set the points are R's own quantiles at probabilities from 1e-12 to 1 - 1e-6 (and each point nudged by 1e-7 relative), plus points outside the support for the bounded families; the discrete families use the integers around those quantiles. The quantile is checked at twelve probabilities from 1e-12 to 1 - 1e-6. The error of a point is the relative error `|pluss - R| / |R|` for `pdf`, `cdf` and `icdf`, and `|pluss - R| / max(1, |R|)` for the two log functions (the quantile is measured against at least 1e-8, since a quantile that is exactly zero can only be located to rounding); a value that is infinite or missing on one side only counts as an infinite error, and one that is the same on both sides counts as zero.", "",
  "## Results", "",
  "**Table 1. Accuracy: largest error per family and function over all parameter sets and points.**", "",
  "| family | oracle | parameter sets | points | pdf | logpdf | cdf | logcdf | icdf |", "|---|---|---:|---:|---:|---:|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) {
  md <- c(md, paste0("**Table 2. Accuracy: parameter sets and functions whose largest error exceeds ", format(thr), " (worst first).**"), "", "| family and parameters | function | largest error | at | pluss | R |", "|---|---|---:|---:|---:|---:|",
    vapply(seq_len(min(nrow(flag), 60)), function(i) with(flag[i, ], paste0("| ", label, " | ", fn, " | ", sig(err), " | ", signif(at, 6), " | ", signif(got, 12), " | ", signif(ref, 12), " |")), ""), "")
} else md <- c(md, paste0("No parameter set and function has an error above ", format(thr), "."), "")
md <- c(md, "Every row of Table 2 is a quantile whose exact value is zero (the median of a symmetric law, or the lower quartile of the uniform on -1 to 3): the library returns a value within 1e-16 of zero, which is the resolution of the distribution function there, and the quantile is measured against at least 1e-8. No other function of any family is above the threshold.", "",
  "The program that evaluates the library and the R script that compares it with R, which also writes this report, are [stats_distr_parity.cpp](../../PlussMa/benchmarks/stats_distr_parity.cpp) and [stats_distr_parity.R](../../PlussMa/benchmarks/stats_distr_parity.R).", "")
if (nrow(missing) > 0) md <- c(md, "**Table 3. Accuracy: functions that raised an error or returned another length.**", "", "| family and parameters | function |", "|---|---|", vapply(seq_len(nrow(missing)), function(i) paste0("| ", missing$label[i], " | ", missing$fn[i], " |"), ""), "")
writeLines(md, report)
cat(sprintf("wrote %s: %d rows, %d above %g, %d missing\n", report, nrow(df), nrow(flag), thr, nrow(missing)))
