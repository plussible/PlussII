# Hypothesis-test parity: R against pluss, on the same data.
#
#   Rscript stats_tests_parity.R <pluss program> <work folder> [report.md] [matlab program]
#
# The program is stats_tests_parity.cpp (any command that takes <cases> <output>). The script writes the cases, runs the
# program, recomputes every reported value with R (its own test functions where it has them, a closed formula written
# in R otherwise; MATLAB for the Jarque-Bera p-value when a MATLAB program is given) and writes the comparison as a report.
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/STATS_TESTS_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)
set.seed(20261229)

alt <- c("two.sided", "less", "greater")   # pluss Tail::Both, Left, Right
C <- list()
add <- function(test, args, x, y = numeric(0), ref, label, oracle = "R") {
  C[[length(C) + 1]] <<- list(test = test, args = args, x = x, y = y, ref = ref, label = label, oracle = oracle)
}
sd1 <- function(x) sqrt(var(x))

# data sets: normal, skewed, tied integers, different sizes
xn12 <- rnorm(12, 1, 1.5); yn15 <- rnorm(15, 0.5, 2.5); xn40 <- rnorm(40, 1, 1); yn40 <- xn40 + rnorm(40, 0.3, 0.8)
xn200 <- rnorm(200); xs30 <- rexp(30); ys25 <- rexp(25, 0.6); xt25 <- rpois(25, 3); yt30 <- rpois(30, 4)
xd10 <- c(rnorm(10)) + 0.5; yd10 <- rnorm(10)   # no ties, exact rank tests

kolm <- function(neff, d) { l <- (sqrt(neff) + 0.12 + 0.11 / sqrt(neff)) * d; j <- 1:200; min(1, max(0, 2 * sum((-1)^(j - 1) * exp(-2 * j^2 * l^2)))) }
tt <- function(r) list(stat = unname(r$statistic), p = r$p.value)
# one-sample t
for (d in list(list("n12", xn12, 0.5), list("n40", xn40, 1), list("exp30", xs30, 0.8))) for (a in 0:2) {
  r <- t.test(d[[2]], mu = d[[3]], alternative = alt[a + 1])
  ref <- c(tt(r), dof = unname(r$parameter), std_err = unname(r$stderr))
  if (a == 0) ref <- c(ref, ci_lo = r$conf.int[1], ci_hi = r$conf.int[2])
  add("ttest", c(d[[3]], a), d[[2]], ref = ref, label = paste0("ttest ", d[[1]], " ", alt[a + 1]))
}
for (a in 0:2) {
  r <- t.test(xn40, yn40, paired = TRUE, alternative = alt[a + 1])
  ref <- c(tt(r), dof = unname(r$parameter), std_err = unname(r$stderr))
  if (a == 0) ref <- c(ref, ci_lo = r$conf.int[1], ci_hi = r$conf.int[2])
  add("ttest_paired", a, xn40, yn40, ref = ref, label = paste0("ttest_paired ", alt[a + 1]))
}
for (pair in list(list("n12/n15", xn12, yn15), list("exp30/exp25", xs30, ys25))) for (ev in 1:0) for (a in 0:2) {
  r <- t.test(pair[[2]], pair[[3]], var.equal = ev == 1, alternative = alt[a + 1])
  ref <- c(tt(r), dof = unname(r$parameter), std_err = unname(r$stderr))
  if (a == 0) ref <- c(ref, ci_lo = r$conf.int[1], ci_hi = r$conf.int[2])
  add("ttest2", c(a, ev), pair[[2]], pair[[3]], ref = ref, label = paste0("ttest2 ", pair[[1]], if (ev == 1) " equal" else " unequal", " variance ", alt[a + 1]))
}
# z test (formula)
for (a in 0:2) {
  x <- xn40; mu <- 0.7; sg <- 1.1; n <- length(x); se <- sg / sqrt(n); z <- (mean(x) - mu) / se
  p <- c(2 * pnorm(-abs(z)), pnorm(z), pnorm(-z))[a + 1]
  ref <- list(stat = z, p = p, std_err = se)
  if (a == 0) ref <- c(ref, ci_lo = mean(x) - qnorm(0.975) * se, ci_hi = mean(x) + qnorm(0.975) * se)
  add("ztest", c(mu, sg, a), x, ref = ref, label = paste0("ztest n40 ", alt[a + 1]), oracle = "formula")
}
# variance test (formula)
for (a in 0:2) {
  x <- xn12; v0 <- 1.8; n <- length(x); s2 <- var(x); st <- (n - 1) * s2 / v0
  P <- pchisq(st, n - 1)
  p <- c(2 * min(P, 1 - P), P, 1 - P)[a + 1]
  ref <- list(stat = st, p = p, dof = n - 1)
  if (a == 0) ref <- c(ref, ci_lo = (n - 1) * s2 / qchisq(0.975, n - 1), ci_hi = (n - 1) * s2 / qchisq(0.025, n - 1))
  add("vartest", c(v0, a), x, ref = ref, label = paste0("vartest n12 ", alt[a + 1]), oracle = "formula")
}
for (nm in c("vartest2", "f_ratio")) for (a in 0:2) {
  r <- var.test(xn12, yn15, alternative = alt[a + 1])
  ref <- list(stat = unname(r$statistic), p = r$p.value, dof1 = unname(r$parameter[1]), dof2 = unname(r$parameter[2]))
  if (a == 0) ref <- c(ref, ci_lo = r$conf.int[1], ci_hi = r$conf.int[2])
  add(nm, a, xn12, yn15, ref = ref, label = paste0(nm, " n12/n15 ", alt[a + 1]))
}
# rank sum: exact without ties, approximate with ties (continuity correction)
for (a in 0:2) {
  r <- suppressWarnings(wilcox.test(xd10, yd10, exact = TRUE, alternative = alt[a + 1]))
  add("ranksum", c(a, 1), xd10, yd10, ref = list(u = unname(r$statistic), p = r$p.value), label = paste0("ranksum n10/n10 exact ", alt[a + 1]))
  r <- suppressWarnings(wilcox.test(xt25, yt30, exact = FALSE, correct = TRUE, alternative = alt[a + 1]))
  add("ranksum", c(a, 2), xt25, yt30, ref = list(u = unname(r$statistic), p = r$p.value), label = paste0("ranksum ties 25/30 approximate ", alt[a + 1]))
  r <- suppressWarnings(wilcox.test(xn40, yn40 + 1, exact = FALSE, correct = TRUE, alternative = alt[a + 1]))
  add("ranksum", c(a, 2), xn40, yn40 + 1, ref = list(u = unname(r$statistic), p = r$p.value), label = paste0("ranksum n40/n40 approximate ", alt[a + 1]))
}
# signed rank
for (a in 0:2) {
  r <- suppressWarnings(wilcox.test(xd10, mu = 0.2, exact = TRUE, alternative = alt[a + 1]))
  add("signrank", c(a, 1, 0.2), xd10, ref = list(wplus = unname(r$statistic), p = r$p.value), label = paste0("signrank n10 exact ", alt[a + 1]))
  r <- suppressWarnings(wilcox.test(xn40, mu = 0.6, exact = FALSE, correct = FALSE, alternative = alt[a + 1]))
  add("signrank", c(a, 2, 0.6), xn40, ref = list(wplus = unname(r$statistic), p = r$p.value), label = paste0("signrank n40 approximate ", alt[a + 1]))
  r <- suppressWarnings(wilcox.test(xn40, yn40, paired = TRUE, exact = FALSE, correct = FALSE, alternative = alt[a + 1]))
  add("signrank_paired", c(a, 2), xn40, yn40, ref = list(wplus = unname(r$statistic), p = r$p.value), label = paste0("signrank paired n40 approximate ", alt[a + 1]))
  r <- suppressWarnings(wilcox.test(xd10, yd10, paired = TRUE, exact = TRUE, alternative = alt[a + 1]))
  add("signrank_paired", c(a, 1), xd10, yd10, ref = list(wplus = unname(r$statistic), p = r$p.value), label = paste0("signrank paired n10 exact ", alt[a + 1]))
}
# sign test
for (a in 0:2) for (d in list(list("n12", xn12, 0.8), list("n40", xn40, 1.1))) {
  x <- d[[2]]; m <- d[[3]]; pos <- sum(x > m); neg <- sum(x < m)
  r <- binom.test(pos, pos + neg, 0.5, alternative = alt[a + 1])
  add("signtest", c(a, m), x, ref = list(p = r$p.value, positives = pos, negatives = neg), label = paste0("signtest ", d[[1]], " ", alt[a + 1]))
}
# Kolmogorov-Smirnov
for (a in 0:2) for (d in list(list("n12", xn12, 1, 1.5), list("n40", xn40, 1, 1), list("exp30", xs30, 1, 1))) for (ex in 1:2) {
  r <- suppressWarnings(ks.test(d[[2]], "pnorm", d[[3]], d[[4]], exact = ex == 1, alternative = alt[a + 1]))
  pv <- r$p.value; orc <- "R"
  if (ex == 2 && a == 0) { pv <- kolm(length(d[[2]]), unname(r$statistic)); orc <- "formula" }
  add("kstest", c(d[[3]], d[[4]], a, ex), d[[2]], ref = list(stat = unname(r$statistic), p = pv), label = paste0("kstest ", d[[1]], if (ex == 1) " exact " else " asymptotic ", alt[a + 1]), oracle = orc)
}
for (a in 0:2) for (ex in 1:2) {
  r <- suppressWarnings(ks.test(xn12, yn15, exact = ex == 1, alternative = alt[a + 1]))
  pv <- r$p.value; orc <- "R"
  if (ex == 2 && a == 0) { pv <- kolm(12 * 15 / 27, unname(r$statistic)); orc <- "formula" }
  add("kstest2", c(a, ex), xn12, yn15, ref = list(stat = unname(r$statistic), p = pv), label = paste0("kstest2 n12/n15", if (ex == 1) " exact " else " asymptotic ", alt[a + 1]), oracle = orc)
}
# normality tests: MATLAB's jbtest (finite-sample tables) when MATLAB is given, else the chi-square limit
matlab <- if (length(args) >= 4 && nzchar(args[4])) args[4] else NULL
jbp <- function(x, fallback) {
  if (is.null(matlab)) return(fallback)
  f <- file.path(work, "jb_in.csv"); o <- file.path(work, "jb_out.csv")
  writeLines(formatC(x, digits = 17, format = "g"), f)
  code <- sprintf("x = readmatrix('%s'); [~, p] = jbtest(x); writematrix(p, '%s', 'Delimiter', ',');", f, o)
  system2(matlab, c("-batch", shQuote(code)), stdout = FALSE, stderr = FALSE)
  as.numeric(readLines(o))
}
mom <- function(x) { n <- length(x); m2 <- mean((x - mean(x))^2); list(n = n, S = mean((x - mean(x))^3) / m2^1.5, K = mean((x - mean(x))^4) / m2^2) }
JB <- list()
for (d in list(list("normal n10", rnorm(10)), list("normal n25", rnorm(25)), list("n30", rnorm(30)), list("normal n50", rnorm(50)), list("normal n100", rnorm(100)), list("n200", xn200), list("exp n60", rexp(60)), list("exp200", rexp(200)), list("t5 n500", rt(500, 5)), list("normal n1000", rnorm(1000)), list("t5 n3000", rt(3000, 5)))) {
  m <- mom(d[[2]]); jb <- m$n / 6 * (m$S^2 + (m$K - 3)^2 / 4)
  add("jbtest", numeric(0), d[[2]], ref = list(stat = jb, skewness = m$S, kurtosis = m$K), label = paste0("jbtest ", d[[1]]), oracle = "formula")
  JB[[length(JB) + 1]] <- list(case = length(C), label = d[[1]], n = m$n, jb = jb, matlab = jbp(d[[2]], NA))
  n <- m$n; y <- m$S * sqrt((n + 1) * (n + 3) / (6 * (n - 2)))
  b2 <- 3 * (n^2 + 27 * n - 70) * (n + 1) * (n + 3) / ((n - 2) * (n + 5) * (n + 7) * (n + 9))
  W2 <- -1 + sqrt(2 * (b2 - 1)); dl <- 1 / sqrt(log(sqrt(W2))); al <- sqrt(2 / (W2 - 1)); zs <- dl * asinh(y / al)
  E <- 3 * (n - 1) / (n + 1); vb <- 24 * n * (n - 2) * (n - 3) / ((n + 1)^2 * (n + 3) * (n + 5)); xx <- (m$K - E) / sqrt(vb)
  sb <- 6 * (n^2 - 5 * n + 2) / ((n + 7) * (n + 9)) * sqrt(6 * (n + 3) * (n + 5) / (n * (n - 2) * (n - 3)))
  A <- 6 + 8 / sb * (2 / sb + sqrt(1 + 4 / sb^2)); t1 <- 1 - 2 / (9 * A); den <- 1 + xx * sqrt(2 / (A - 4))
  t2 <- sign(den) * ((1 - 2 / A) / abs(den))^(1 / 3); zk <- (t1 - t2) / sqrt(2 / (9 * A)); k2 <- zs^2 + zk^2
  add("normaltest", numeric(0), d[[2]], ref = list(stat = k2, p = pchisq(k2, 2, lower.tail = FALSE), skewness = m$S, kurtosis = m$K, jb = jb, jb_p = pchisq(jb, 2, lower.tail = FALSE)), label = paste0("normaltest ", d[[1]]), oracle = "formula")
}
# one-way analysis of variance
g1 <- c(rnorm(8, 1), rnorm(11, 1.8), rnorm(9, 0.4)); gr1 <- rep(1:3, c(8, 11, 9))
g2 <- c(rexp(20), rexp(15, 0.5), rexp(25, 2), rexp(10)); gr2 <- rep(1:4, c(20, 15, 25, 10))
for (d in list(list("3 groups", g1, gr1), list("4 groups", g2, gr2))) {
  r <- oneway.test(d[[2]] ~ factor(d[[3]]), var.equal = TRUE); sm <- summary(aov(d[[2]] ~ factor(d[[3]])))[[1]]
  add("anova_1w", numeric(0), d[[2]], d[[3]], ref = list(stat = unname(r$statistic), p = r$p.value, dof_between = unname(r$parameter[1]), dof_within = unname(r$parameter[2]), ss_between = sm[1, 2], ss_within = sm[2, 2]), label = paste0("anova_1w ", d[[1]]))
}
# chi-square
obs <- c(18, 22, 31, 29); pr0 <- c(0.2, 0.2, 0.3, 0.3)
r <- chisq.test(obs, p = pr0); add("chisq_gof", 0, obs, pr0 * sum(obs), ref = list(stat = unname(r$statistic), p = r$p.value, dof = unname(r$parameter)), label = "chisq_gof four cells")
st <- unname(r$statistic); add("chisq_gof", 1, obs, pr0 * sum(obs), ref = list(stat = st, p = pchisq(st, 2, lower.tail = FALSE), dof = 2), label = "chisq_gof four cells, one parameter estimated", oracle = "formula")
obs2 <- c(5, 9, 14, 22, 30, 12, 8); r <- chisq.test(obs2); add("chisq_gof", 0, obs2, ref = list(stat = unname(r$statistic), p = r$p.value, dof = unname(r$parameter)), label = "chisq_gof seven cells, equal expected")
tb <- matrix(c(20, 15, 30, 25, 35, 10), 2, byrow = TRUE); r <- chisq.test(tb, correct = FALSE)
add("chisq_indep", 2, as.vector(t(tb)), ref = list(stat = unname(r$statistic), p = r$p.value, dof = unname(r$parameter)), label = "chisq_indep 2 by 3")
tb <- matrix(c(12, 5, 7, 9, 13, 6, 4, 8, 15, 11, 9, 5), 4, byrow = TRUE); r <- chisq.test(tb, correct = FALSE)
add("chisq_indep", 4, as.vector(t(tb)), ref = list(stat = unname(r$statistic), p = r$p.value, dof = unname(r$parameter)), label = "chisq_indep 4 by 3")
# binomial test (the interval is Wilson in pluss: formula)
wilson <- function(k, n, a = 0.05) { z <- qnorm(1 - a / 2); ph <- k / n; den <- 1 + z^2 / n; c((ph + z^2 / (2 * n) - z * sqrt(ph * (1 - ph) / n + z^2 / (4 * n^2))) / den, (ph + z^2 / (2 * n) + z * sqrt(ph * (1 - ph) / n + z^2 / (4 * n^2))) / den) }
for (cs in list(c(7, 20, 0.5), c(33, 60, 0.4), c(2, 40, 0.1), c(0, 15, 0.5))) for (a in 0:2) {
  r <- binom.test(cs[1], cs[2], cs[3], alternative = alt[a + 1]); w <- wilson(cs[1], cs[2])
  add("binomtest", c(cs, a), numeric(0), ref = list(p = r$p.value, estimate = cs[1] / cs[2], lower = w[1], upper = w[2]), label = paste0("binomtest ", cs[1], " of ", cs[2], " null ", cs[3], " ", alt[a + 1]))
}
# Fisher
for (tb in list(c(3, 1, 1, 3), c(12, 5, 29, 31), c(1, 9, 11, 3), c(8, 2, 1, 5))) for (a in 0:2) {
  r <- fisher.test(matrix(tb, 2, byrow = TRUE), alternative = alt[a + 1])
  add("fisher_exact", c(tb, a), numeric(0), ref = list(p = r$p.value, odds_ratio = tb[1] * tb[4] / (tb[2] * tb[3])), label = paste0("fisher_exact ", paste(tb, collapse = ","), " ", alt[a + 1]))
}
# symmetry: McNemar and Bowker
for (cc in 1:0) {
  tb <- matrix(c(35, 12, 5, 28), 2, byrow = TRUE); r <- mcnemar.test(tb, correct = cc == 1)
  add("symmetry_test", c(2, cc), as.vector(t(tb)), ref = list(stat = unname(r$statistic), p = r$p.value, dof = 1), label = paste0("symmetry_test 2 by 2", if (cc == 1) " corrected" else " uncorrected"))
}
tb <- matrix(c(20, 5, 3, 8, 25, 6, 9, 2, 30), 3, byrow = TRUE)
bw <- 0; df <- 0; for (i in 1:2) for (j in (i + 1):3) if (tb[i, j] + tb[j, i] > 0) { bw <- bw + (tb[i, j] - tb[j, i])^2 / (tb[i, j] + tb[j, i]); df <- df + 1 }
add("symmetry_test", c(3, 0), as.vector(t(tb)), ref = list(stat = bw, p = pchisq(bw, df, lower.tail = FALSE), dof = df), label = "symmetry_test 3 by 3 (Bowker)", oracle = "formula")
# Cohen's kappa (formulas)
kap <- function(tb, wt) {
  k <- nrow(tb); n <- sum(tb); p <- tb / n; ri <- rowSums(p); cj <- colSums(p)
  W <- switch(wt + 1, diag(k), 1 - abs(outer(1:k, 1:k, "-")) / (k - 1), 1 - (outer(1:k, 1:k, "-") / (k - 1))^2)
  po <- sum(W * p); pe <- sum(W * outer(ri, cj)); kp <- (po - pe) / (1 - pe)
  out <- list(kappa = kp)
  if (wt == 0) {
    pe0 <- sum(ri * cj); po0 <- sum(diag(p))
    nse <- sqrt(pe0 + pe0^2 - sum(ri * cj * (ri + cj))) / ((1 - pe0) * sqrt(n))
    A <- sum(diag(p) * ((1 - pe0) - (cj + ri) * (1 - po0))^2)
    B <- (1 - po0)^2 * sum(sapply(1:k, function(i) sum(sapply(setdiff(1:k, i), function(j) p[i, j] * (cj[i] + ri[j])^2))))
    Cc <- (po0 * pe0 - 2 * pe0 + po0)^2
    se <- sqrt((A + B - Cc) / (n * (1 - pe0)^4))
    z <- kp / nse
    out <- c(out, list(std_error = se, null_std_error = nse, z = z, p = 2 * pnorm(-abs(z)), lower = kp - qnorm(0.975) * se, upper = kp + qnorm(0.975) * se))
  }
  out
}
for (tb in list(matrix(c(40, 6, 4, 10), 2, byrow = TRUE), matrix(c(22, 5, 3, 4, 18, 6, 2, 7, 25), 3, byrow = TRUE))) for (wt in 0:2) {
  if (nrow(tb) == 2 && wt > 0) next
  add("cohen_kappa", c(nrow(tb), wt), as.vector(t(tb)), ref = kap(tb, wt), label = paste0("cohen_kappa ", nrow(tb), " by ", nrow(tb), c(" unweighted", " linear weights", " quadratic weights")[wt + 1]), oracle = "formula")
}

fmt <- function(v) paste(formatC(v, digits = 17, format = "g"), collapse = " ")
lines <- vapply(seq_along(C), function(i) { s <- C[[i]]; paste0(i, " ", s$test, " ", fmt(s$args), " | ", fmt(s$x), " | ", fmt(s$y)) }, "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
st <- system2(exe, c(cases, outf))
if (st != 0 || !file.exists(outf)) stop("the pluss program failed")
raw <- strsplit(readLines(outf), " ")
got <- list(); errs <- character()
for (r in raw) {
  if (r[2] == "ERR") errs[r[1]] <- paste(r[-(1:2)], collapse = " ") else got[[paste(r[1], r[2])]] <- as.numeric(r[3])
}
rows <- list()
for (i in seq_along(C)) {
  s <- C[[i]]
  if (!is.na(errs[as.character(i)])) { rows[[length(rows) + 1]] <- list(test = s$test, label = s$label, key = "(raised an error)", err = Inf, got = NA, ref = NA, oracle = s$oracle, msg = errs[[as.character(i)]]); next }
  for (k in names(s$ref)) {
    g <- got[[paste(i, k)]]; r <- as.numeric(s$ref[[k]])
    if (is.null(g)) { rows[[length(rows) + 1]] <- list(test = s$test, label = s$label, key = k, err = Inf, got = NA, ref = r, oracle = s$oracle, msg = "missing"); next }
    e <- if (isTRUE(g == r)) 0 else if (is.finite(g) && is.finite(r)) abs(g - r) / max(abs(r), 1e-300) else Inf
    rows[[length(rows) + 1]] <- list(test = s$test, label = s$label, key = k, err = e, got = g, ref = r, oracle = s$oracle, msg = "")
  }
}
df <- do.call(rbind, lapply(rows, function(r) data.frame(test = r$test, label = r$label, key = r$key, err = r$err, got = if (is.na(r$got)) NA else r$got, ref = if (is.na(r$ref)) NA else r$ref, oracle = r$oracle, msg = r$msg)))
write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)

# Jarque-Bera p-value: the simulated null distribution is the oracle (R has no finite-sample Jarque-Bera test)
jbsim <- function(n, reps) {
  out <- numeric(0); chunk <- max(1, floor(2e7 / n))
  while (length(out) < reps) {
    X <- matrix(rnorm(n * chunk), n); mu <- colMeans(X); Xc <- X - rep(mu, each = n)
    m2 <- colMeans(Xc^2); out <- c(out, n / 6 * (colMeans(Xc^3)^2 / m2^3 + 0.25 * (colMeans(Xc^4) / m2^2 - 3)^2))
  }
  sort(out)
}
jbrows <- list()
for (j in JB) {
  reps <- as.integer(min(2e6, max(2e5, 6e8 / j$n)))
  sim <- jbsim(j$n, reps); pm <- sum(sim >= j$jb) / length(sim); se <- sqrt(max(pm, 1 / length(sim)) * (1 - pm) / length(sim))
  g <- got[[paste(j$case, "p")]]
  ok <- if (pm == 0) g <= 5 / length(sim) else abs(g - pm) <= 4 * se
  jbrows[[length(jbrows) + 1]] <- list(label = j$label, n = j$n, jb = j$jb, g = g, pm = pm, se = se, reps = length(sim), matlab = j$matlab, ok = ok)
}
sig <- function(v) ifelse(is.na(v), "n/a", ifelse(v == 0, "0", formatC(v, digits = 2, format = "e")))
thr <- 1e-8
tests <- unique(df$test)
tab <- vapply(tests, function(t) {
  d <- df[df$test == t, ]
  pe <- d$err[d$key == "p"]; oe <- d$err[d$key != "p"]
  paste0("| ", t, " | ", d$oracle[1], " | ", length(unique(d$label)), " | ", nrow(d), " | ", sig(if (length(pe)) max(pe) else NA), " | ", sig(if (length(oe)) max(oe) else NA), " |")
}, "")
flag <- df[df$err > thr, ]; flag <- flag[order(-flag$err), ]
md <- c("# Stats hypothesis tests against R", "",
  "The tests of `pluss::subsp::stats::inference::hypothesis` compared with R on the same data: the t tests, the variance tests, the rank tests, the Kolmogorov-Smirnov tests, the analysis of variance, the chi-square tests, the binomial and Fisher exact tests, the symmetry tests and Cohen's kappa. R's own test functions are the oracle where R has them (`t.test`, `var.test`, `wilcox.test`, `ks.test`, `oneway.test`, `chisq.test`, `binom.test`, `fisher.test`, `mcnemar.test`) and a simulation of the null distribution for the Jarque-Bera p-value (R has no finite-sample version; MATLAB's `jbtest` is listed beside it); the z test, the variance test of one sample, the D'Agostino-Pearson test, the asymptotic Kolmogorov-Smirnov p-value with the Stephens correction (R's asymptotic p-value omits the correction), the Wilson interval, Bowker's test and kappa have no R base function and are compared with the defining formula written in R. The report says which oracle each row used.", "",
  "## Environment", "", "| Item | Value |", "|---|---|", paste0("| Date | ", Sys.Date(), " |"), paste0("| R | ", R.version.string, " on ", R.version$platform, " |"), paste0("| Cases | ", length(C), " test cases, ", nrow(df), " compared values |"), "",
  "## How the cases are chosen", "",
  "The data are seeded draws: normal samples of 10, 12, 15, 40 and 200 values, skewed exponential samples, integer samples with ties, and three- and four-group samples. Every test runs with each tail (both, left, right) where it has one, and every rank or Kolmogorov-Smirnov test runs with the exact and with the asymptotic p-value where both exist. Exact rank tests use samples without ties, since R has no exact distribution with ties. The error of a value is the relative error `|pluss - R| / |R|`; a value equal on both sides counts as zero. The confidence intervals are compared for the two-sided tests.", "",
  "## Results", "",
  "**Table 1. Accuracy: largest relative error per test, split between the p-value and every other reported value.**", "", "| test | oracle | cases | values | p-value | other values |", "|---|---|---:|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) {
  md <- c(md, paste0("**Table 2. Accuracy: values whose error exceeds ", format(thr), " (worst first).**"), "", "| case | value | error | pluss | R |", "|---|---|---:|---:|---:|",
    vapply(seq_len(min(nrow(flag), 80)), function(i) with(flag[i, ], paste0("| ", label, " | ", key, " | ", sig(err), " | ", signif(got, 12), " | ", signif(ref, 12), " |")), ""), "")
} else md <- c(md, paste0("No value has an error above ", format(thr), "."), "")
jbtab <- vapply(jbrows, function(r) paste0("| ", r$label, " | ", r$n, " | ", signif(r$jb, 6), " | ", signif(r$g, 6), " | ", if (r$pm == 0) paste0("< ", signif(1 / r$reps, 2)) else paste0(signif(r$pm, 4), " (+/- ", signif(r$se, 2), ")"), " | ", if (is.na(r$matlab)) "n/a" else signif(r$matlab, 4), " | ", if (r$ok) "within 4 standard errors" else "outside", " |"), "")
md <- c(md, "**Table 3. Accuracy: Jarque-Bera p-value against the simulated null distribution (hundreds of thousands to two million simulated samples of each size).**", "", "| sample | n | statistic | pluss | simulated | MATLAB | verdict |", "|---|---:|---:|---:|---:|---:|---|", jbtab, "",
  "The Jarque-Bera p-value is read from a table of the simulated null for sample sizes below a few thousand, as in MATLAB, since the chi-square limit is a poor guide there. MATLAB's own table stops at 0.001 and 0.5 and reports those values beyond; pluss continues the tail, so the simulated value, not MATLAB, is the oracle.", "")
md <- c(md, "The program that runs the tests in the library and the R script that compares it with R, which also writes this report, are [stats_tests_parity.cpp](../../PlussMa/benchmarks/stats_tests_parity.cpp) and [stats_tests_parity.R](../../PlussMa/benchmarks/stats_tests_parity.R).", "")
writeLines(md, report)
cat(sprintf("wrote %s: %d cases, %d values, %d above %g\n", report, length(C), nrow(df), nrow(flag), thr))
