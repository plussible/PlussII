# Actuarial parity: closed-form definitions written in R (and R's own distribution functions for the loss laws) against the
# pluss actuarial tools, on seeded data. No actuarial package is installed, so each oracle is the textbook formula.
#
#   Rscript actuarial_parity.R <pluss program> <work folder> [report.md]
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/ACTUARIAL_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)
set.seed(20270102)
CASES <- list()
add <- function(tool, group, label, scal, vecs, ref, tol = 1e-9) CASES[[length(CASES) + 1]] <<- list(tool = tool, group = group, label = label, scal = scal, vecs = vecs, ref = ref, tol = tol)

surv_of <- function(q) c(1, cumprod(1 - q))
pmf_of <- function(q) { s <- surv_of(q); n <- length(q); c(s[1:n] * q, s[n + 1]) }

# ---- mortality laws and life tables
for (spec in list(list(b = 2e-5, c = 1.10, ages = c(30, 40, 50, 60, 70, 80, 90, 100)), list(b = 3.5e-6, c = 1.13, ages = 20:110))) {
  mu <- spec$b * spec$c^spec$ages; q <- 1 - exp(-mu); s <- surv_of(q)
  add("gompertz", "Mortality laws", sprintf("Gompertz b=%g c=%g, %d ages", spec$b, spec$c, length(spec$ages)), c(spec$b, spec$c, 1e5), list(spec$ages),
      list(qx = q, force = mu, px = 1 - q, survival = s, pmf = pmf_of(q), lx = 1e5 * s))
}
for (spec in list(list(a = 5e-4, b = 2e-5, c = 1.10, ages = c(30, 45, 60, 75, 90)), list(a = 1.2e-3, b = 4e-6, c = 1.12, ages = 25:105))) {
  mu <- spec$a + spec$b * spec$c^spec$ages; q <- 1 - exp(-mu); s <- surv_of(q)
  add("makeham", "Mortality laws", sprintf("Makeham a=%g b=%g c=%g, %d ages", spec$a, spec$b, spec$c, length(spec$ages)), c(spec$a, spec$b, spec$c, 250000), list(spec$ages),
      list(qx = q, force = mu, px = 1 - q, survival = s, pmf = pmf_of(q), lx = 250000 * s))
}
curtate <- function(q) { s <- surv_of(q); n <- length(q); c(vapply(0:(n - 1), function(t) sum(s[(t + 2):(n + 1)]) / s[t + 1], 0), 0) }
for (n in c(5, 25, 80)) {
  q <- sort(runif(n, 0.001, 0.2)) ; if (n == 80) q <- pmin(0.0005 * 1.1^(seq_len(n) - 1) * 1.0, 0.95)
  s <- surv_of(q); radix <- 1e5; l <- radix * s
  add("life_table", "Life tables", sprintf("Life table from %d one-year rates", n), radix, list(q),
      list(lx = l, dx = l[-(n + 1)] - l[-1], px = l[-1] / l[-(n + 1)], qx_back = 1 - l[-1] / l[-(n + 1)], px_qx = 1 - q, force = -log(1 - q), hazard = cumsum(-log(1 - q)),
           qx_force = q, pmf = pmf_of(q), curtate_mean = sum(s[-1]), curtate_curve = curtate(q), lx_px = l, qx_px = q, survival_force = c(1, exp(-cumsum(-log(1 - q))))))
}
for (k in 1:3) {
  years <- c(4, 6, 10)[k]; sel <- runif(2, 0.001, 0.01); ult <- sort(runif(12, 0.01, 0.1)); out <- c(sel, ult[seq_len(years - 2)])
  add("select", "Life tables", sprintf("Select and ultimate rates over %d years", years), years, list(sel, ult), list(qx = out, qx_model = out))
}
q1 <- 0.01; add("select", "Life tables", "Select and ultimate with a single ultimate rate", 6, list(c(0.01, 0.02), 0.03), list(qx = c(0.01, 0.02, rep(0.03, 4)), qx_model = c(0.01, 0.02, rep(0.03, 4))))

# ---- present values of life benefits and commutation columns
for (spec in list(list(n = 3, i = 0.03), list(n = 10, i = 0.05), list(n = 30, i = 0.0275), list(n = 45, i = 0.08))) {
  n <- spec$n; i <- spec$i; v <- 1 / (1 + i)
  q <- pmin(0.002 * 1.12^(seq_len(n) - 1) + runif(n, 0, 0.001), 0.9); s <- surv_of(q); t <- 0:n
  D <- v^t * s; N <- c(rev(cumsum(rev(D[-(n + 1)]))), 0); C <- v^(1:n) * (s[-(n + 1)] - s[-1]); M <- c(rev(cumsum(rev(C))), 0)
  A <- (M + D[n + 1]) / D; a <- N / D; P <- A[1] / a[1]
  term <- sum(v^(1:n) * s[1:n] * q); pe <- v^n * s[n + 1]
  add("epv", "Present values", sprintf("Unit benefits over %d years at %.4g", n, i), i, list(q),
      list(survival = s, annuity_due = sum(v^(0:(n - 1)) * s[1:n]), annuity_immediate = sum(v^(1:n) * s[2:(n + 1)]), term = term, pure_endowment = pe, endowment = term + pe,
           premium = P, reserve = A - a * P))
  radix <- 1e5
  add("commutation", "Present values", sprintf("Commutation columns over %d years at %.4g", n, i), c(i, radix), list(q),
      list(lx = radix * s, dx = radix * (s[-(n + 1)] - s[-1]), D = radix * D, N = radix * N, C = radix * C, M = radix * M))
}
# ---- valuation operator
for (spec in list(list(n = 5, i = 0.04), list(n = 20, i = 0.06), list(n = 1, i = 0.02))) {
  n <- spec$n; i <- spec$i; v <- 1 / (1 + i); q <- pmin(0.003 * 1.1^(0:(n + 2)), 0.9); s <- surv_of(q)
  df <- exp(-(0.01 + 0.002 * (0:(n + 2))) * (0:(n + 2)))
  ann <- function(a, b) sum(v^(a:b) * s[(a:b) + 1])
  dth <- function(bn) sum(bn * v^(1:n) * s[1:n] * q[1:n])
  add("valuation", "Valuation operator", sprintf("Cash flows over %d years at %.4g", n, i), c(i, n), list(q, df),
      list(annuity_start = 1000 * ann(0, n - 1), annuity_end = 1000 * ann(1, n), death = dth(50000), survival = 50000 * v^n * s[n + 1],
           endowment = dth(50000) + 20000 * v^n * s[n + 1], annuity_curve = sum(df[1:n] * s[1:n])))
}

# ---- loss models
for (spec in list(list(lam = 3.2, r = 4.5, p = 0.35, mu = 7, sg = 1.1, sh = 2.5, sc = 800, lo = 100, m = 2500, v = 3e6), list(lam = 0.4, r = 1.2, p = 0.8, mu = 5.5, sg = 0.4, sh = 12, sc = 15, lo = 0, m = 180, v = 4000))) {
  Mn <- function(l, s2) NULL
  en <- spec$r * (1 - spec$p) / spec$p; vn <- spec$r * (1 - spec$p) / spec$p^2
  lnm <- exp(spec$mu + spec$sg^2 / 2); lnv <- (exp(spec$sg^2) - 1) * exp(2 * spec$mu + spec$sg^2)
  add("loss_moments", "Frequency and severity", sprintf("Moments with lambda=%g, r=%g, mu=%g", spec$lam, spec$r, spec$mu), c(spec$lam, spec$r, spec$p, spec$mu, spec$sg, spec$sh, spec$sc, spec$lo, spec$m, spec$v), list(),
      list(poisson_mean = spec$lam, poisson_var = spec$lam, negbin_mean = en, negbin_var = vn, lognormal_mean = lnm, lognormal_var = lnv,
           gamma_mean = spec$lo + spec$sh * spec$sc, gamma_var = spec$sh * spec$sc^2, cpois_mean = spec$lam * spec$m, cpois_var = spec$lam * (spec$v + spec$m^2),
           cnegbin_mean = en * spec$m, cnegbin_var = en * spec$v + vn * spec$m^2, aggregate_mean = spec$lam * lnm, aggregate_var = spec$lam * lnv + spec$lam * lnm^2))
  mx <- 30
  add("loss_pmf", "Frequency and severity", sprintf("Counts 0..%d with lambda=%g and r=%g", mx, spec$lam, spec$r), c(spec$lam, spec$r, spec$p, mx), list(),
      list(poisson = dpois(0:mx, spec$lam), negbin = dnbinom(0:mx, size = spec$r, prob = spec$p)))
}
for (spec in list(list(n = 400, d = 1000, L = 4000, share = 0.6), list(n = 37, d = 250, L = 50, share = 1), list(n = 5, d = 1e6, L = 10, share = 0.25))) {
  x <- round(rlnorm(spec$n, 7, 1.2), 2); ex <- pmax(x - spec$d, 0); ly <- pmin(ex, spec$L)
  add("layers", "Layers and limits", sprintf("%d losses, attachment %g, limit %g", spec$n, spec$d, spec$L), c(spec$d, spec$L, spec$share), list(x),
      list(excess = ex, layer = ly, layer_premium = mean(ly), stoploss = mean(ex), op_deductible = ex, op_limit = pmin(x, spec$L), op_coinsurance = spec$share * x,
           op_layer = spec$share * ly, op_mean = mean(x)))
}
lev_ln <- function(mu, s, d) exp(mu + s^2 / 2) * pnorm((log(d) - mu - s^2) / s) + d * pnorm((log(d) - mu) / s, lower.tail = FALSE)
lev_ga <- function(k, th, loc, d) { cc <- d - loc; if (cc <= 0) d else loc + k * th * pgamma(cc, k + 1, scale = th) + cc * pgamma(cc, k, scale = th, lower.tail = FALSE) }
for (spec in list(list(mu = 7, s = 1.1, k = 2.5, th = 800, loc = 100, att = 2000, lim = 5000, cap = 3000), list(mu = 4, s = 0.5, k = 8, th = 10, loc = 0, att = 60, lim = 40, cap = 150),
                  list(mu = 9, s = 2, k = 0.8, th = 5000, loc = 50, att = 1e4, lim = 1e5, cap = 2e4))) {
  add("lev", "Limited expected values", sprintf("Lognormal(%g, %g) and gamma(%g, %g) at cap %g", spec$mu, spec$s, spec$k, spec$th, spec$cap),
      c(spec$mu, spec$s, spec$k, spec$th, spec$loc, spec$att, spec$lim, spec$cap), list(),
      list(lognormal_lev = lev_ln(spec$mu, spec$s, spec$cap), lognormal_layer = lev_ln(spec$mu, spec$s, spec$att + spec$lim) - lev_ln(spec$mu, spec$s, spec$att),
           gamma_lev = lev_ga(spec$k, spec$th, spec$loc, spec$cap), gamma_layer = lev_ga(spec$k, spec$th, spec$loc, spec$att + spec$lim) - lev_ga(spec$k, spec$th, spec$loc, spec$att)), tol = 1e-6)
}

# ---- ratemaking
for (n in c(4, 12)) {
  Ex <- round(runif(n, 50, 900), 1); Ex[2] <- 0; Lo <- round(Ex * runif(n, 20, 200), 2); Pc <- round(runif(n, 40, 160), 2); Mn <- round(runif(n, 40, 160), 2)
  fr <- runif(n, 0.02, 0.3); sv <- runif(n, 500, 5000)
  Fx <- 12; Vr <- 0.22; Pr <- 0.06; K <- 400
  pc <- ifelse(Ex == 0, 0, Lo / Ex); z <- Ex / (Ex + K); ind <- (pc + Fx) / (1 - Vr - Pr); rc <- ind / Pc - 1
  add("ratemaking", "Ratemaking and credibility", sprintf("%d classes with a zero-exposure class", n), c(Fx, Vr, Pr, K), list(Lo, Ex, Pc, Mn, fr, sv),
      list(claim_cost = Ex * fr * sv, pure_premium = sum(Lo) / sum(Ex), loss_ratio = sum(Lo) / sum(Pc), premium_curve = pc, ratio_curve = Lo / Pc, weight = z, blend = z * pc + (1 - z) * Mn,
           indicated = ind, rate_change = rc, experience_change = rc, op_pure = pc, op_indicated = ind, op_rate_change = rc, op_credibility = z * pc + (1 - z) * Mn))
}

# ---- loss triangles
for (spec in list(list(m = 4, seedmul = 1), list(m = 7, seedmul = 2), list(m = 10, seedmul = 3))) {
  m <- spec$m; inc <- matrix(0, m, m); base <- runif(m, 800, 1500); dev <- cumprod(c(1, runif(m - 1, 0.5, 0.9)))
  for (i in 1:m) for (j in 1:m) inc[i, j] <- base[i] * dev[j] * runif(1, 0.9, 1.1)
  Tc <- t(apply(inc, 1, cumsum)); Tobs <- Tc; for (i in 1:m) for (j in 1:m) if (i + j > m + 1) Tobs[i, j] <- 0
  f <- vapply(1:(m - 1), function(j) { r <- 1:(m - j); sum(Tobs[r, j + 1]) / sum(Tobs[r, j]) }, 0)
  cdf <- rev(cumprod(rev(c(f, 1)))); latest <- vapply(1:m, function(i) Tobs[i, m + 1 - i], 0); ult <- latest * cdf[m + 1 - (1:m)]
  expu <- round(base * sum(dev[1:2]) * 3.2, 0); pr <- 1 / cdf[m + 1 - (1:m)]
  add("triangle", "Loss triangles", sprintf("Cumulative triangle, %d origin years", m), c(m, m), list(as.vector(t(Tobs)), expu, pr, latest),
      list(age_factors = f, cdf = cdf, ultimate = ult, reserve = ult - latest, op_age = f, op_cdf = cdf, op_ultimate = ult, op_reserve = ult - latest,
           bf_ultimate = latest + expu * (1 - pr), bf_reserve = expu * (1 - pr), op_bf_ultimate = latest + expu * (1 - pr), op_bf_reserve = expu * (1 - pr)))
}

fmt <- function(z) paste(formatC(z, digits = 17, format = "g"), collapse = " ")
lines <- vapply(seq_along(CASES), function(i) { s <- CASES[[i]]; paste0(i, " ", s$tool, " ", fmt(s$scal), if (length(s$vecs)) paste0(" | ", paste(vapply(s$vecs, fmt, ""), collapse = " | ")) else "") }, "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
if (system2(exe, c(cases, outf)) != 0 || !file.exists(outf)) stop("the pluss program failed")
got <- list(); errs <- character()
for (r in strsplit(readLines(outf), " ")) { if (r[2] == "ERR") errs[r[1]] <- paste(r[-(1:2)], collapse = " ") else got[[paste(r[1], r[2])]] <- as.numeric(r[-(1:2)]) }
rows <- list()
for (i in seq_along(CASES)) {
  s <- CASES[[i]]
  if (!is.na(errs[as.character(i)])) { rows[[length(rows) + 1]] <- data.frame(group = s$group, label = s$label, key = paste("error:", errs[as.character(i)]), err = Inf, tol = s$tol); next }
  for (k in names(s$ref)) {
    g <- got[[paste(i, k)]]; r <- as.numeric(s$ref[[k]])
    e <- if (is.null(g) || length(g) != length(r)) Inf else max(abs(g - r) / pmax(abs(r), 1e-6 * max(abs(r)), 1e-300))
    rows[[length(rows) + 1]] <- data.frame(group = s$group, label = s$label, key = k, err = e, tol = s$tol)
  }
}
df <- do.call(rbind, rows); write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)
sig <- function(z) ifelse(z == 0, "0", formatC(z, digits = 2, format = "e"))
groups <- unique(df$group)
tab <- vapply(groups, function(g) { d <- df[df$group == g, ]; paste0("| ", g, " | ", length(unique(d$label)), " | ", nrow(d), " | ", sig(max(d$err)), " | ", sig(d$tol[1]), " |") }, "")
flag <- df[df$err > df$tol, ]; flag <- flag[order(-flag$err), ]
md <- c("# Actuarial tools against closed-form definitions in R", "",
  "The actuarial tools of `pluss::subsp::actuarial` (mortality laws, life tables, present values of life benefits, commutation columns, the valuation operator, loss frequency and severity models, layers and limited expected values, ratemaking and credibility, and chain-ladder and Bornhuetter-Ferguson reserving) compared with the textbook definitions written in R, using R's own distribution functions for the loss laws. No actuarial package is installed in R, so each oracle is the formula the tool's documentation states. The data are seeded and the same file feeds both programs.", "",
  "## Environment", "", "| Item | Value |", "|---|---|", paste0("| Date | ", Sys.Date(), " |"), paste0("| R | ", R.version.string, " on ", R.version$platform, " |"), paste0("| Cases | ", length(C), " calls, ", nrow(df), " compared values |"), "",
  "## Results", "",
  "The error of a value is the largest relative error `|pluss - R| / |R|` over its elements, where an element smaller than one millionth of the largest element of its vector is measured against that millionth. The limited expected values integrate a density numerically in the library and are compared to 1e-6; every other value is compared to 1e-9.", "",
  "**Table 1. Accuracy: largest relative error per group of tools.**", "", "| group | calls | values | largest error | allowed |", "|---|---:|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) md <- c(md, "**Table 2. Accuracy: values above their allowed error (worst first).**", "", "| call | value | error | allowed |", "|---|---|---:|---:|", vapply(seq_len(min(nrow(flag), 60)), function(i) with(flag[i, ], paste0("| ", label, " | ", key, " | ", sig(err), " | ", sig(tol), " |")), ""), "") else md <- c(md, "No value is above its allowed error.", "")
md <- c(md, "The program that runs the tools in the library and the R script that compares it with R, which also writes this report, are [actuarial_parity.cpp](../../PlussMa/benchmarks/actuarial_parity.cpp) and [actuarial_parity.R](../../PlussMa/benchmarks/actuarial_parity.R).", "")
writeLines(md, report)
cat(sprintf("wrote %s: %d calls, %d values, %d above allowed\n", report, length(CASES), nrow(df), nrow(flag)))
