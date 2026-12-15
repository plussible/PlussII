% MATLAB comparators for series_bench: same operations, float32 (single), sizes and shapes as series_bench.cpp / series_bench.py.
%   matlab -batch "series_vs_matlab('<output json lines file>')"
% Times use timeit (seconds, converted to ms by tm); timeit warns that sub-microsecond calls are measured inaccurately; those rows are overhead-bound. MATLAB's own multithreading is left at its default.
% There is no rfft in MATLAB (fft of a real signal returns the full spectrum), so only fft is compared.
function series_vs_matlab(outfile)
  out = fopen(outfile, 'w');
  emit = @(op, n, ms) fprintf(out, '{"lib":"matlab","op":"%s","n":%d,"ms":%.6f}\n', op, n, ms);
  rng(1);
  for n = [1000 100000 10000000]
    a = randn(n, 1, 'single'); b = randn(n, 1, 'single'); cond = a > 0;
    emit('add', n, tm(@() a + b)); emit('mul', n, tm(@() a .* b));
    emit('exp', n, tm(@() exp(a))); emit('sin', n, tm(@() sin(a)));
    emit('relu', n, tm(@() max(a, 0))); emit('where', n, tm(@() wh(cond, a, b)));
    emit('sum', n, tm(@() sum(a))); emit('mean', n, tm(@() mean(a))); emit('std', n, tm(@() std(a)));
    emit('cumsum', n, tm(@() cumsum(a))); emit('cumprod', n, tm(@() cumprod(a)));
    emit('sort', n, tm(@() sort(a))); emit('argsort', n, tm(@() argsort(a)));
  end
  m = randn(1000, 1000, 'single');
  emit('sum_dim1', 1000000, tm(@() sum(m, 2)));
  emit('softmax_dim1', 1000000, tm(@() softmax_rows(m)));
  emit('logsumexp_dim1', 1000000, tm(@() lse_rows(m)));
  for n = [64 256 1024]
    x = randn(n, n, 'single'); y = randn(n, n, 'single');
    emit('matmul', n, tm(@() x * y));
  end
  for n = [1024 65536 1048576]
    x = randn(n, 1, 'single'); emit('fft', n, tm(@() abs(fft(x))));
  end
  fclose(out);
end
function r = wh(c, a, b), r = b; r(c) = a(c); end
function i = argsort(a), [~, i] = sort(a); end
function s = softmax_rows(m), e = exp(m - max(m, [], 2)); s = e ./ sum(e, 2); end
function r = lse_rows(m), mx = max(m, [], 2); r = mx + log(sum(exp(m - mx), 2)); end
function ms = tm(f), ms = timeit(f) * 1e3; end
