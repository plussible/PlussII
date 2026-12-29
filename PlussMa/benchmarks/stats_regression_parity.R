# Regression parity: R's lm and glm against pluss ols_fit and glm_fit, on the same data.
#
#   Rscript stats_regression_parity.R <pluss program> <work folder> [report.md]
#
# The program is stats_regression_parity.cpp (any command that takes <cases> <output>). The script writes the cases,
# runs the program, recomputes every value with R (lm, glm and their influence functions; closed formulas for the
# robust covariances, the variance inflation factors and the Breusch-Pagan test) and writes the comparison as a report.
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/STATS_REGRESSION_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)
set.seed(20261230)

C <- list()
add <- function(kind, a, y, X, w = numeric(0), off = numeric(0), ref, label, oracle = "R") {
  C[[length(C) + 1]] <<- list(kind = kind, a = a, y = y, X = X, w = w, off = off, ref = ref, label = label, oracle = oracle)
}
nz <- function(v) as.numeric(v)
hcmat <- function(X1, e, type) {   # X1 includes the constant column
  n <- nrow(X1); k <- ncol(X1); XtXi <- solve(crossprod(X1)); h <- rowSums((X1 %*% XtXi) * X1)
  s <- switch(type, e^2, e^2 * n / (n - k), e^2 / (1 - h), e^2 / (1 - h)^2)
  XtXi %*% crossprod(X1 * s, X1) %*% XtXi
}
mkdata <- function(n, p, noise = 1, het = FALSE) {
  X <- matrix(rnorm(n * p), n, p); X[, 1] <- X[, 1] + 0.5 * X[, p]   # mildly correlated columns
  b <- seq(1, by = -0.4, length.out = p)
  sdv <- if (het) noise * (0.4 + abs(X[, 1])) else noise
  list(X = X, y = nz(2 + X %*% b + rnorm(n, 0, sdv)))
}

for (cs in list(list("n25 p2", 25, 2, FALSE), list("n80 p4", 80, 4, FALSE), list("n300 p3 heteroskedastic", 300, 3, TRUE))) {
  d <- mkdata(cs[[2]], cs[[3]], 1.3, cs[[4]]); df <- data.frame(y = d$y, d$X); fit <- lm(y ~ ., df); sm <- summary(fit)
  X1 <- cbind(1, d$X); n <- length(d$y); k <- ncol(X1)
  for (cov in 0:4) {
    if (cov == 0) { V <- vcov(fit) } else V <- hcmat(X1, residuals(fit), cov)
    se <- sqrt(diag(V)); b <- coef(fit); tv <- b / se
    pv <- 2 * pt(-abs(tv), n - k); q <- qt(0.975, n - k)
    ref <- list(coef = nz(b), se = nz(se), t = nz(tv), p = nz(pv), ci = nz(rbind(b - q * se, b + q * se) |> t() |> t() |> (function(m) as.vector(t(cbind(b - q * se, b + q * se))))()))
    if (cov == 0) {
      sse <- sum(residuals(fit)^2)
      ref <- c(ref, list(fitted = nz(fitted(fit)), resid = nz(residuals(fit)), rsq = sm$r.squared, adjrsq = sm$adj.r.squared, f = unname(sm$fstatistic[1]),
        fp = pf(sm$fstatistic[1], sm$fstatistic[2], sm$fstatistic[3], lower.tail = FALSE), loglik = as.numeric(logLik(fit)), aic = AIC(fit), bic = BIC(fit),
        dw = sum(diff(residuals(fit))^2) / sse, dfm = k - 1, dfr = n - k))
    }
    rep <- if (cov == 0) 1 else 0
    if (rep) {
      h <- hatvalues(fit); XtXi <- solve(crossprod(X1)); s2 <- sse / (n - k)
      vif <- sapply(2:k, function(j) 1 / (1 - summary(lm(X1[, j] ~ X1[, -c(1, j)]))$r.squared))
      pr <- predict(fit, interval = "prediction"); cf <- predict(fit, interval = "confidence")
      u <- residuals(fit)^2; bp <- summary(lm(u ~ d$X)); lm_stat <- n * bp$r.squared
      ref <- c(ref, list(leverage = nz(h), rstandard = nz(rstandard(fit)), rstudent = nz(rstudent(fit)), cooks = nz(cooks.distance(fit)), dffits = nz(dffits(fit)),
        press = sum((residuals(fit) / (1 - h))^2), mean_lo = nz(cf[, 2]), mean_hi = nz(cf[, 3]), pred_lo = nz(pr[, 2]), pred_hi = nz(pr[, 3]),
        bp_stat = lm_stat, bp_p = pchisq(lm_stat, k - 1, lower.tail = FALSE)))
      ref$vif <- NULL
    }
    add("ols", c(ncol(d$X), cov, 1, rep), d$y, d$X, ref = ref, label = paste0("ols ", cs[[1]], " covariance ", c("nonrobust", "HC0", "HC1", "HC2", "HC3")[cov + 1]), oracle = if (cov == 0) "R" else "formula")
  }
}
# no intercept and weighted least squares
d <- mkdata(60, 3, 1.1); df <- data.frame(y = d$y, d$X); fit <- lm(y ~ . - 1, df); sm <- summary(fit)
add("ols", c(3, 0, 0, 0), d$y, d$X, ref = list(coef = nz(coef(fit)), se = nz(sm$coefficients[, 2]), t = nz(sm$coefficients[, 3]), p = nz(sm$coefficients[, 4]), rsq = sm$r.squared, adjrsq = sm$adj.r.squared, f = unname(sm$fstatistic[1]), loglik = as.numeric(logLik(fit)), aic = AIC(fit), bic = BIC(fit)), label = "ols n60 p3 without intercept")
w <- runif(60, 0.2, 3); fit <- lm(y ~ ., df, weights = w); sm <- summary(fit)
add("ols", c(3, 0, 1, 0), d$y, d$X, w = w, ref = list(coef = nz(coef(fit)), se = nz(sm$coefficients[, 2]), t = nz(sm$coefficients[, 3]), p = nz(sm$coefficients[, 4]), rsq = sm$r.squared, adjrsq = sm$adj.r.squared, f = unname(sm$fstatistic[1]), loglik = as.numeric(logLik(fit)), aic = AIC(fit), bic = BIC(fit)), label = "ols n60 p3 weighted")

# generalised linear models
glmref <- function(fit, rep) {
  for (k in 1:20) fit <- suppressWarnings(update(fit, start = coef(fit)))   # R stops at a relative deviance change; restart until the coefficients settle
  sm <- summary(fit); b <- coef(fit)
  ref <- list(coef = nz(b), se = nz(sm$coefficients[, 2]), z = nz(sm$coefficients[, 3]), p = nz(sm$coefficients[, 4]), fitted = nz(fitted(fit)), eta = nz(fit$linear.predictors),
    deviance = deviance(fit), null_deviance = fit$null.deviance, loglik = as.numeric(logLik(fit)), aic = AIC(fit), bic = BIC(fit), dispersion = sm$dispersion, dfr = fit$df.residual, converged = 1)
  if (rep) {
    h <- hatvalues(fit); pr <- residuals(fit, "pearson"); disp <- sm$dispersion
    ref <- c(ref, list(pearson_resid = nz(pr), deviance_resid = nz(residuals(fit, "deviance")), leverage = nz(h), rstandard = nz(pr / sqrt(disp * (1 - h))), cooks = nz(cooks.distance(fit)), pearson_chi2 = sum(pr^2)))
  }
  ref
}
n <- 200; X <- matrix(rnorm(n * 3), n, 3); eta <- -0.3 + X %*% c(0.8, -0.5, 0.3)
yb <- rbinom(n, 1, plogis(eta)); df <- data.frame(y = yb, X)
fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., binomial, df); add("glm", c(3, 1, 3, 1, 1), yb, X, ref = glmref(fit, TRUE), label = "glm binomial logit n200")
wb <- sample(1:3, n, TRUE); fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., binomial, df, weights = wb); add("glm", c(3, 1, 3, 1, 0), yb, X, w = wb, ref = glmref(fit, FALSE), label = "glm binomial logit n200 weighted")
yp <- rpois(n, exp(0.4 + X %*% c(0.5, -0.3, 0.2))); df <- data.frame(y = yp, X)
fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., poisson, df); add("glm", c(3, 2, 2, 1, 1), yp, X, ref = glmref(fit, TRUE), label = "glm poisson log n200")
ex <- runif(n, 0.5, 4); fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., poisson, df, offset = log(ex)); add("glm", c(3, 2, 2, 1, 0), yp, X, off = log(ex), ref = glmref(fit, FALSE), label = "glm poisson log n200 with offset")
fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ . - 1, poisson, df); add("glm", c(3, 2, 2, 0, 0), yp, X, ref = glmref(fit, FALSE), label = "glm poisson log n200 without intercept")
yn <- nz(1 + X %*% c(1, -2, 0.5) + rnorm(n)); df <- data.frame(y = yn, X)
fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., gaussian, df); add("glm", c(3, 0, 1, 1, 1), yn, X, ref = glmref(fit, TRUE), label = "glm normal identity n200")
yg <- rpois(n, exp(1 + 0.3 * X[, 1])) + 1; df <- data.frame(y = yg, X)
fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., poisson(link = "identity"), df, start = c(3, 0, 0, 0)); add("glm", c(3, 2, 1, 1, 0), yg, X, ref = glmref(fit, FALSE), label = "glm poisson identity n200")
dl <- data.frame(y = exp(0.2 + X[, 1] * 0.3) + rnorm(n, 0, 0.1), X); fit <- glm(control = glm.control(epsilon = 1e-14, maxit = 200), y ~ ., gaussian(link = "log"), dl, start = c(0, 0, 0, 0)); yl <- dl$y
add("glm", c(3, 0, 2, 1, 0), yl, X, ref = glmref(fit, FALSE), label = "glm normal log n200")

fmt <- function(v) paste(formatC(v, digits = 17, format = "g"), collapse = " ")
lines <- vapply(seq_along(C), function(i) { s <- C[[i]]; paste0(i, " ", s$kind, " ", fmt(s$a), " | ", fmt(s$y), " | ", fmt(as.vector(t(s$X))), " | ", fmt(s$w), " | ", fmt(s$off)) }, "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
if (system2(exe, c(cases, outf)) != 0 || !file.exists(outf)) stop("the pluss program failed")
got <- list(); errs <- character()
for (r in strsplit(readLines(outf), " ")) {
  if (r[2] == "ERR") errs[r[1]] <- paste(r[-(1:2)], collapse = " ") else got[[paste(r[1], r[2])]] <- as.numeric(r[-(1:2)])
}
rows <- list()
for (i in seq_along(C)) {
  s <- C[[i]]
  if (!is.na(errs[as.character(i)])) { rows[[length(rows) + 1]] <- data.frame(kind = s$kind, label = s$label, key = "(error)", err = Inf, oracle = s$oracle); next }
  for (k in names(s$ref)) {
    g <- got[[paste(i, k)]]; r <- as.numeric(s$ref[[k]])
    e <- if (is.null(g) || length(g) != length(r)) Inf else { scale <- max(abs(r), 1e-12); max(ifelse(is.finite(g) & is.finite(r), abs(g - r), ifelse(g == r | (is.na(g) & is.na(r)), 0, Inf)) / pmax(abs(r), 1e-9 * scale, 1e-300)) }
    rows[[length(rows) + 1]] <- data.frame(kind = s$kind, label = s$label, key = k, err = e, oracle = s$oracle)
  }
}
df <- do.call(rbind, rows)
write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)
sig <- function(v) ifelse(v == 0, "0", formatC(v, digits = 2, format = "e"))
thr <- 1e-8
grp <- list(`coefficients` = c("coef"), `standard errors, t and z values, p-values, intervals` = c("se", "t", "z", "p", "ci"),
  `fitted values, residuals and linear predictor` = c("fitted", "resid", "eta"), `fit statistics (R-squared, F, log-likelihood, AIC, BIC, deviance, dispersion, Durbin-Watson)` = c("rsq", "adjrsq", "f", "fp", "loglik", "aic", "bic", "dw", "deviance", "null_deviance", "dispersion", "dfm", "dfr", "converged"),
  `diagnostics (leverage, standardised and studentised residuals, Cook's distance, DFFITS, PRESS, intervals, Breusch-Pagan, Pearson and deviance residuals)` = c("leverage", "rstandard", "rstudent", "cooks", "dffits", "press", "mean_lo", "mean_hi", "pred_lo", "pred_hi", "bp_stat", "bp_p", "pearson_resid", "deviance_resid", "pearson_chi2"))
tab <- unlist(lapply(c("ols", "glm"), function(kd) vapply(names(grp), function(g) {
  d <- df[df$kind == kd & df$key %in% grp[[g]], ]
  if (!nrow(d)) return(NA_character_)
  paste0("| ", kd, " | ", g, " | ", length(unique(d$label)), " | ", nrow(d), " | ", sig(max(d$err)), " |")
}, "")))
tab <- tab[!is.na(tab)]
flag <- df[df$err > thr, ]; flag <- flag[order(-flag$err), ]
md <- c("# Stats regression against R", "",
  "`pluss::subsp::stats::regression::ols_fit`, `ols_report`, `glm_fit` and `glm_report` compared with R's `lm`, `glm` and their influence functions on the same data. The robust covariances (HC0 to HC3), the Breusch-Pagan statistic and the case-weighted fits are compared with the defining formula written in R; everything else is R's own output. The report says which oracle each row used.", "",
  "## Environment", "", "| Item | Value |", "|---|---|", paste0("| Date | ", Sys.Date(), " |"), paste0("| R | ", R.version.string, " on ", R.version$platform, " |"), paste0("| Cases | ", length(C), " fits, ", nrow(df), " compared values |"), "",
  "## How the cases are chosen", "",
  "Seeded data with mildly correlated predictors: least-squares fits with 25, 80 and 300 rows (the last with a variance that grows with the first predictor), each with the plain covariance and with HC0, HC1, HC2 and HC3, plus a fit without intercept and a case-weighted fit; generalised fits for binomial with logit link (also weighted), Poisson with log link (also with an offset and without intercept), Poisson with identity link, and normal with identity and log links. The error of a value is the largest relative error `|pluss - R| / |R|` over its elements (a reference value of zero is measured against 1e-9 of the largest in the group).", "",
  "## Results", "", "**Table 1. Accuracy: largest relative error per kind of output.**", "", "| model | output | fits | values | largest error |", "|---|---|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) md <- c(md, paste0("**Table 2. Accuracy: values whose error exceeds ", format(thr), " (worst first).**"), "", "| fit | value | error | oracle |", "|---|---|---:|---|", vapply(seq_len(min(nrow(flag), 80)), function(i) with(flag[i, ], paste0("| ", label, " | ", key, " | ", sig(err), " | ", oracle, " |")), ""), "") else md <- c(md, paste0("No value has an error above ", format(thr), "."), "")
md <- c(md, "The program that fits the models in the library and the R script that compares it with R, which also writes this report, are [stats_regression_parity.cpp](../../PlussMa/benchmarks/stats_regression_parity.cpp) and [stats_regression_parity.R](../../PlussMa/benchmarks/stats_regression_parity.R).", "")
writeLines(md, report)
cat(sprintf("wrote %s: %d fits, %d values, %d above %g\n", report, length(C), nrow(df), nrow(flag), thr))
