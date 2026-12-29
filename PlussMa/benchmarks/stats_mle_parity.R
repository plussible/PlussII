# Maximum-likelihood parity: R (MASS::fitdistr and closed forms) against pluss Distribution::MLE, on the same data.
#
#   Rscript stats_mle_parity.R <pluss program> <work folder> [report.md]
args <- commandArgs(TRUE)
exe <- args[1]; work <- args[2]
here <- dirname(sub("--file=", "", grep("--file=", commandArgs(FALSE), value = TRUE)))
report <- if (length(args) >= 3) args[3] else file.path(here, "../../Benchmarks/PlussMa/STATS_ESTIMATION_PARITY.md")
dir.create(work, showWarnings = FALSE, recursive = TRUE)
suppressMessages(library(MASS))
set.seed(20270101)
C <- list()
add <- function(kind, start, x, ref, label, oracle = "R") C[[length(C) + 1]] <<- list(kind = kind, start = start, x = x, ref = ref, label = label, oracle = oracle)
ctl <- list(reltol = 1e-15, maxit = 5000)
fd <- function(kind, start, x, dist, n_label, st = NULL, oracle = "R", ...) {
  f <- if (is.null(st)) suppressWarnings(fitdistr(x, dist, control = ctl, ...)) else suppressWarnings(fitdistr(x, dist, start = st, control = ctl, ...))
  add(kind, start, x, list(params = unname(f$estimate), loglik = as.numeric(f$loglik), se = unname(f$sd)), n_label, oracle)
}
for (n in c(40, 400)) {
  x <- rnorm(n, 3, 1.7); fd("Normal", c(0, 1), x, "normal", paste0("Normal n", n))
  x <- rlnorm(n, 1, 0.5); fd("Lognormal", c(0, 1), x, "lognormal", paste0("Lognormal n", n))
  x <- rexp(n, 0.7); fd("Exponential", 1, x, "exponential", paste0("Exponential n", n))
  x <- rweibull(n, 1.8, 3); fd("Weibull", c(1, 1), x, "weibull", paste0("Weibull n", n))
  x <- rlogis(n, 2, 1.3); fd("Logistic", c(0, 1), x, "logistic", paste0("Logistic n", n))
  x <- rcauchy(n, 1, 2); fd("Cauchy", c(0, 1), x, "cauchy", paste0("Cauchy n", n), oracle = "R")
  x <- rpois(n, 4.5); fd("Poisson", 1, x, "Poisson", paste0("Poisson n", n))
  x <- rbeta(n, 2.5, 4); fd("Beta", c(1, 1), x, "beta", paste0("Beta n", n), st = list(shape1 = 1, shape2 = 1))
  no <- n + 1; x <- rexp(no) * sample(c(-1, 1), no, TRUE) * 1.5 + 2;  # an odd count, so the median is unique
   m <- median(x); b <- mean(abs(x - m))
  add("Laplace", c(0, 1), x, list(params = c(m, b), loglik = sum(-log(2 * b) - abs(x - m) / b)), paste0("Laplace n", no), "formula")
  x <- sqrt(-2 * log(runif(n))) * 2.2; s <- sqrt(mean(x^2) / 2)
  add("Rayleigh", 1, x, list(params = s, loglik = sum(log(x / s^2) - x^2 / (2 * s^2))), paste0("Rayleigh n", n), "formula")
  x <- rgeom(n, 0.3) + 1; p <- 1 / mean(x)
  add("Geometric", 0.5, x, list(params = p, loglik = sum(log(p) + (x - 1) * log1p(-p))), paste0("Geometric n", n), "formula")
}
fmt <- function(z) paste(formatC(z, digits = 17, format = "g"), collapse = " ")
lines <- vapply(seq_along(C), function(i) { s <- C[[i]]; paste0(i, " ", s$kind, " ", fmt(s$start), " | ", fmt(s$x)) }, "")
cases <- file.path(work, "cases.txt"); outf <- file.path(work, "pluss.txt")
writeLines(lines, cases)
if (system2(exe, c(cases, outf)) != 0 || !file.exists(outf)) stop("the pluss program failed")
got <- list(); errs <- character()
for (r in strsplit(readLines(outf), " ")) { if (r[2] == "ERR") errs[r[1]] <- paste(r[-(1:2)], collapse = " ") else got[[paste(r[1], r[2])]] <- as.numeric(r[-(1:2)]) }
tols <- c(params = 1e-5, loglik = 1e-9, se = 1e-3)
rows <- list()
for (i in seq_along(C)) {
  s <- C[[i]]
  if (!is.na(errs[as.character(i)])) { rows[[length(rows) + 1]] <- data.frame(kind = s$kind, label = s$label, key = "(error)", err = Inf, tol = 0, oracle = s$oracle); next }
  for (k in names(s$ref)) {
    g <- got[[paste(i, k)]]; r <- as.numeric(s$ref[[k]])
    e <- if (is.null(g) || length(g) != length(r)) Inf else max(abs(g - r) / pmax(abs(r), 1e-10))
    rows[[length(rows) + 1]] <- data.frame(kind = s$kind, label = s$label, key = k, err = e, tol = tols[[k]], oracle = s$oracle)
  }
}
df <- do.call(rbind, rows); write.csv(df, file.path(work, "parity_rows.csv"), row.names = FALSE)
sig <- function(z) ifelse(z == 0, "0", formatC(z, digits = 2, format = "e"))
kinds <- unique(df$kind)
tab <- vapply(kinds, function(k) { d <- df[df$kind == k, ]; cell <- function(key) { dd <- d[d$key == key, ]; if (!nrow(dd)) "n/a" else sig(max(dd$err)) }
  paste0("| ", k, " | ", d$oracle[1], " | ", length(unique(d$label)), " | ", cell("params"), " | ", cell("loglik"), " | ", cell("se"), " |") }, "")
flag <- df[df$err > df$tol, ]; flag <- flag[order(-flag$err), ]
md <- c("# Stats maximum-likelihood fits against R", "",
  "`pluss::subsp::stats::distr::Distribution::MLE` compared with R: `MASS::fitdistr` (with a tight optimiser tolerance) for the normal, lognormal, exponential, Weibull, logistic, Cauchy, Poisson and beta laws, and the closed-form estimates written in R for the Laplace, Rayleigh and geometric laws. Each family is fitted to a sample of 40 and to one of 400 values. The report says which oracle each row used.", "",
  "## Environment", "", "| Item | Value |", "|---|---|", paste0("| Date | ", Sys.Date(), " |"), paste0("| R | ", R.version.string, " on ", R.version$platform, " |"), paste0("| Cases | ", length(C), " fits, ", nrow(df), " compared values |"), "",
  "## Results", "",
  "The error of a value is the largest relative error `|pluss - R| / |R|` over its elements. The estimates are compared to 1e-5, since both programs stop an iterative search at their own tolerance; the log-likelihood at the estimates, which is flat there, to 1e-9; the standard errors, which both programs take from a numerical second derivative, to 1e-3.", "",
  "**Table 1. Accuracy: largest relative error per family.**", "", "| family | oracle | fits | estimates | log-likelihood | standard errors |", "|---|---|---:|---:|---:|---:|", tab, "")
if (nrow(flag) > 0) md <- c(md, "**Table 2. Accuracy: values above their allowed error (worst first).**", "", "| fit | value | error | allowed |", "|---|---|---:|---:|", vapply(seq_len(min(nrow(flag), 60)), function(i) with(flag[i, ], paste0("| ", label, " | ", key, " | ", sig(err), " | ", sig(tol), " |")), ""), "") else md <- c(md, "No value is above its allowed error.", "")
md <- c(md, "The program that fits the models in the library and the R script that compares it with R, which also writes this report, are [stats_mle_parity.cpp](../../PlussMa/benchmarks/stats_mle_parity.cpp) and [stats_mle_parity.R](../../PlussMa/benchmarks/stats_mle_parity.R).", "")
writeLines(md, report)
cat(sprintf("wrote %s: %d fits, %d values, %d above allowed\n", report, length(C), nrow(df), nrow(flag)))
