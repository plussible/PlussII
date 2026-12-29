# Time-series parity: R against pluss, on the same series.
#
#   Rscript stats_ts_parity.R <pluss program> <work folder> [report.md]
#
# The program is stats_ts_parity.cpp (any command that takes <cases> <output>). The script writes the cases, runs the
# program, recomputes every value with R (acf, pacf, Box.test, decompose and arima where R has them, a closed formula
# written in R for the ARCH test, the stationarity tests and the unbiased autocorrelations) and writes the comparison.
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/STATS_TIMESERIES_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)
set.seed(20261231)

C <- list()
add <- function(tool, a, x, ref, label, oracle = "R", tol = 1e-8) C[[length(C) + 1]] <<- list(tool = tool, a = a, x = x, ref = ref, label = label, oracle = oracle, tol = tol)
v <- function(z) as.numeric(z)

ar2 <- v(arima.sim(list(ar = c(0.6, -0.3)), 200) + 2)
ma1 <- v(arima.sim(list(ma = 0.6), 150))
arma <- v(arima.sim(list(ar = 0.5, ma = 0.4), 250) + 1)
rw <- v(cumsum(rnorm(150, 0.1)))
seas <- v(10 + 0.05 * (1:132) + 3 * sin(2 * pi * (1:132) / 12) + rnorm(132))
sarsim <- local({ w <- arima.sim(list(ar = 0.5, ma = c(rep(0, 11), 0.5)), 144); v(diffinv(w, lag = 12, xi = rep(0, 12))[1:144] + 0.1 * (1:144) + 20) })
seasp <- v(exp(2 + 0.01 * (1:96)) * (1 + 0.3 * sin(2 * pi * (1:96) / 12)) * exp(rnorm(96, 0, 0.03)))
arch <- local({ n <- 400; e <- numeric(n); s2 <- 1; for (t in 1:n) { s2 <- 0.2 + 0.6 * (if (t > 1) e[t - 1]^2 else 0); e[t] <- sqrt(s2) * rnorm(1) }; e })
sets <- list(ar2 = ar2, ma1 = ma1, rw = rw, seasonal = seas)

# autocorrelation
unb <- function(x, K, demean) { n <- length(x); if (demean) x <- x - mean(x); c0 <- sum(x^2) / n; sapply(0:K, function(k) if (k == 0) 1 else sum(x[(k + 1):n] * x[1:(n - k)]) / (n - k) / c0) }
dl <- function(r, K) { phi <- matrix(0, K, K); out <- numeric(K); out[1] <- phi[1, 1] <- r[2]
  for (k in 2:K) { num <- r[k + 1] - sum(phi[k - 1, 1:(k - 1)] * r[k:2]); den <- 1 - sum(phi[k - 1, 1:(k - 1)] * r[2:k]); phi[k, k] <- num / den
    phi[k, 1:(k - 1)] <- phi[k - 1, 1:(k - 1)] - phi[k, k] * phi[k - 1, (k - 1):1]; out[k] <- phi[k, k] }; out }
for (nm in names(sets)) { x <- sets[[nm]]
  add("acf", c(20, 0, 1), x, list(acf = v(acf(x, 20, plot = FALSE)$acf)), paste0("acf ", nm, " biased"))
  add("acf", c(20, 1, 1), x, list(acf = unb(x, 20, TRUE)), paste0("acf ", nm, " unbiased"), "formula")
  add("acf", c(15, 0, 0), x, list(acf = v(acf(x, 15, plot = FALSE, demean = FALSE)$acf)), paste0("acf ", nm, " without demeaning"))
  add("pacf", c(20, 0, 1), x, list(pacf = c(1, v(pacf(x, 20, plot = FALSE)$acf))), paste0("pacf ", nm, " biased"))
  add("pacf", c(12, 1, 1), x, list(pacf = c(1, dl(unb(x, 12, TRUE), 12))), paste0("pacf ", nm, " unbiased"), "formula")
  for (L in c(5, 12)) { b <- Box.test(x, L, "Ljung-Box"); add("ljung_box", c(L, 0), x, list(stat = unname(b$statistic), p = pchisq(unname(b$statistic), L, lower.tail = FALSE), dof = L), paste0("ljung_box ", nm, " lag ", L)) }
  b <- Box.test(x, 10, "Ljung-Box", fitdf = 2); add("ljung_box", c(10, 2), x, list(stat = unname(b$statistic), p = pchisq(unname(b$statistic), 8, lower.tail = FALSE), dof = 8), paste0("ljung_box ", nm, " lag 10 with 2 fitted parameters"))
}
# ARCH LM
for (nm in c("arch", "ar2")) for (L in c(1, 4)) {
  x <- if (nm == "arch") arch else ar2; e2 <- (x - mean(x))^2; n <- length(e2)
  D <- embed(e2, L + 1); f <- lm(D[, 1] ~ D[, -1]); lm_stat <- nrow(D) * summary(f)$r.squared
  add("arch_lm", L, x, list(stat = lm_stat, p = pchisq(lm_stat, L, lower.tail = FALSE), dof = L), paste0("arch_lm ", nm, " lags ", L), "formula")
}
# stationarity tests
for (nm in c("ar2", "rw", "seasonal")) for (md in 0:2) for (L in c(0, 2)) {
  y <- sets[[nm]]; n <- length(y); dy <- diff(y); idx <- (L + 1):(n - 1)
  X <- cbind(y[idx]); if (md >= 1) X <- cbind(X, 1); if (md == 2) X <- cbind(X, idx)
  if (L > 0) for (j in 1:L) X <- cbind(X, dy[idx - j])
  f <- lm.fit(X, dy[idx]); res <- f$residuals; s2 <- sum(res^2) / (length(idx) - ncol(X)); se <- sqrt(s2 * solve(crossprod(X))[1, 1])
  add("adf", c(L, md), y, list(stat = f$coefficients[1] / se), paste0("adf ", nm, " ", c("no constant", "with constant", "constant and trend")[md + 1], " lags ", L), "formula")
}
kp <- function(y, l, trend) { n <- length(y); e <- if (trend) residuals(lm(y ~ seq_len(n))) else y - mean(y); S <- cumsum(e)
  s2 <- sum(e^2) / n; if (l > 0) for (j in 1:l) s2 <- s2 + 2 * (1 - j / (l + 1)) * sum(e[(j + 1):n] * e[1:(n - j)]) / n
  list(stat = sum(S^2) / (n^2 * s2), lrv = s2) }
for (nm in c("ar2", "rw", "seasonal")) for (tr in 0:1) for (l in c(0, 4)) { k <- kp(sets[[nm]], l, tr == 1)
  add("kpss", c(l, tr), sets[[nm]], list(stat = k$stat, long_run_var = k$lrv), paste0("kpss ", nm, if (tr) " around a trend" else " around a level", " lags ", l), "formula") }
# classical decomposition
for (cs in list(list("additive", seas, 12, 0), list("multiplicative", seasp, 12, 1))) {
  d <- decompose(ts(cs[[2]], frequency = cs[[3]]), if (cs[[4]]) "multiplicative" else "additive")
  add("decompose", c(cs[[3]], cs[[4]]), cs[[2]], list(trend = v(d$trend), seasonal = v(d$seasonal), resid = v(d$random)), paste0("decompose ", cs[[1]]))
}
# ARIMA by exact maximum likelihood
ctl <- list(reltol = 1e-14, maxit = 2000)
ar_case <- function(label, x, p, d, q, h) {
  n <- length(x)
  f <- if (d == 0) arima(x, order = c(p, d, q), include.mean = TRUE, method = "ML", optim.control = ctl) else arima(x, order = c(p, d, q), xreg = seq_len(n), method = "ML", optim.control = ctl)
  pr <- if (d == 0) predict(f, n.ahead = h) else predict(f, n.ahead = h, newxreg = n + seq_len(h)); co <- coef(f)
  ref <- list(ar = unname(co[grep("^ar", names(co))]), ma = unname(co[grep("^ma", names(co))]), sigma2 = f$sigma2, loglik = f$loglik, forecast = v(pr$pred), se = v(pr$se),
              lower = v(pr$pred - qnorm(0.975) * pr$se), upper = v(pr$pred + qnorm(0.975) * pr$se), level = unname(if (d == 0) co["intercept"] else co["seq_len(n)"]))
  ref <- ref[vapply(ref, function(z) length(z) > 0, TRUE)]
  add("arima", c(p, d, q, 1, h), x, ref, label, tol = 1e-4)
}
ar_case("arima ar2 as (2,0,0) ", ar2, 2, 0, 0, 10)
ar_case("arima ar2 as (1,0,0) ", ar2, 1, 0, 0, 8)
ar_case("arima ma1 as (0,0,1) ", ma1, 0, 0, 1, 10)
ar_case("arima arma as (1,0,1) ", arma, 1, 0, 1, 10)
ar_case("arima random walk with drift as (1,1,0)", rw, 1, 1, 0, 10)
ar_case("arima random walk with drift as (0,1,1)", rw, 0, 1, 1, 10)
sar_case <- function(label, x, o, so, s, h) {
  n <- length(x)
  f <- arima(x, order = o, seasonal = list(order = so, period = s), xreg = seq_len(n), method = "ML", optim.control = ctl); pr <- predict(f, n.ahead = h, newxreg = n + seq_len(h)); co <- coef(f)
  ref <- list(ar = unname(co[grep("^ar", names(co))]), ma = unname(co[grep("^ma", names(co))]), sar = unname(co[grep("^sar", names(co))]), sma = unname(co[grep("^sma", names(co))]),
              sigma2 = f$sigma2, loglik = f$loglik, forecast = v(pr$pred), se = v(pr$se))
  ref <- ref[vapply(ref, function(z) length(z) > 0, TRUE)]
  add("sarima", c(o, so, s, 1, h), x, ref, label, tol = 1e-4)
}
sar_case("sarima seasonal random-walk data with drift as (1,0,0)(0,1,1)12", sarsim, c(1, 0, 0), c(0, 1, 1), 12, 12)
sar_case("sarima seasonal random-walk data with drift as (0,0,1)(0,1,1)12", sarsim, c(0, 0, 1), c(0, 1, 1), 12, 12)

fmt <- function(z) paste(formatC(z, digits = 17, format = "g"), collapse = " ")
lines <- vapply(seq_along(C), function(i) { s <- C[[i]]; paste0(i, " ", s$tool, " ", fmt(s$a), " | ", fmt(s$x)) }, "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
if (system2(exe, c(cases, outf)) != 0 || !file.exists(outf)) stop("the pluss program failed")
got <- list(); errs <- character()
for (r in strsplit(readLines(outf), " ")) { if (r[2] == "ERR") errs[r[1]] <- paste(r[-(1:2)], collapse = " ") else got[[paste(r[1], r[2])]] <- as.numeric(r[-(1:2)]) }
rows <- list()
for (i in seq_along(C)) {
  s <- C[[i]]
  if (!is.na(errs[as.character(i)])) { rows[[length(rows) + 1]] <- data.frame(tool = s$tool, label = s$label, key = "(error)", err = Inf, tol = s$tol, oracle = s$oracle); next }
  for (k in names(s$ref)) {
    g <- got[[paste(i, k)]]; r <- as.numeric(s$ref[[k]])
    e <- if (is.null(g) || length(g) != length(r)) Inf else { ok <- is.finite(g) & is.finite(r); bad <- !ok & !(is.na(g) & is.na(r)) & g != r
      if (any(bad, na.rm = TRUE)) Inf else if (!any(ok)) 0 else max(abs(g[ok] - r[ok]) / pmax(abs(r[ok]), 1e-8 * max(abs(r[ok]), 1e-300), 1e-300)) }
    kt <- if (s$tool %in% c("arima", "sarima") && k == "loglik") 1e-6 else s$tol
    rows[[length(rows) + 1]] <- data.frame(tool = s$tool, label = s$label, key = k, err = e, tol = kt, oracle = s$oracle)
  }
}
df <- do.call(rbind, rows)
write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)
sig <- function(z) ifelse(z == 0, "0", formatC(z, digits = 2, format = "e"))
tools <- unique(df$tool)
tab <- vapply(tools, function(t) { d <- df[df$tool == t, ]; paste0("| ", t, " | ", d$oracle[1], " | ", length(unique(d$label)), " | ", nrow(d), " | ", sig(max(d$err)), " | ", sig(d$tol[1]), " |") }, "")
flag <- df[df$err > df$tol, ]; flag <- flag[order(-flag$err), ]
md <- c("# Stats time series against R", "",
  "The time-series tools of `pluss::subsp::stats::ts` compared with R on the same series: autocorrelation and partial autocorrelation, the Ljung-Box test, the classical decomposition, and the ARIMA and seasonal ARIMA fits by exact maximum likelihood with their forecasts and prediction standard errors. R's `acf`, `pacf`, `Box.test`, `decompose` and `arima` are the oracle where they exist; the unbiased autocorrelations, the ARCH test, the augmented Dickey-Fuller statistic and the KPSS statistic are compared with the defining formula written in R. The report says which oracle each row used.", "",
  "## Environment", "", "| Item | Value |", "|---|---|", paste0("| Date | ", Sys.Date(), " |"), paste0("| R | ", R.version.string, " on ", R.version$platform, " |"), paste0("| Cases | ", length(C), " calls, ", nrow(df), " compared values |"), "",
  "## How the cases are chosen", "",
  "Seeded series: an autoregressive series of 200 values, a moving-average series of 150, an ARMA series of 250, a random walk of 150, a monthly seasonal series of 132 and a multiplicative one of 96, and an ARCH series of 400. The error of a value is the largest relative error `|pluss - R| / |R|` over its elements. The fitted models are compared to 1e-4, since both programs stop an iterative search at their own tolerance; the log-likelihood at the fitted parameters, which is flat there, is compared to 1e-6. Every other value is compared to 1e-8.", "",
  "## Results", "", "**Table 1. Accuracy: largest relative error per tool.**", "", "| tool | oracle | calls | values | largest error | allowed |", "|---|---|---:|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) md <- c(md, "**Table 2. Accuracy: values above their allowed error (worst first).**", "", "| call | value | error | allowed | oracle |", "|---|---|---:|---:|---|", vapply(seq_len(min(nrow(flag), 80)), function(i) with(flag[i, ], paste0("| ", label, " | ", key, " | ", sig(err), " | ", sig(tol), " | ", oracle, " |")), ""), "") else md <- c(md, "No value is above its allowed error.", "")
md <- c(md, "The program that runs the tools in the library and the R script that compares it with R, which also writes this report, are [stats_ts_parity.cpp](../../PlussMa/benchmarks/stats_ts_parity.cpp) and [stats_ts_parity.R](../../PlussMa/benchmarks/stats_ts_parity.R).", "")
writeLines(md, report)
cat(sprintf("wrote %s: %d calls, %d values, %d above allowed\n", report, length(C), nrow(df), nrow(flag)))
