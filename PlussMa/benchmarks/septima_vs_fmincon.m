function septima_vs_fmincon(workdir, outfile)
% fmincon / fminunc rows for septima_vs_minimax_bench.cpp: same data, same starts, analytic gradients supplied.
fid = fopen(outfile, 'w');
for n = [10 100 1000]
  x0 = repmat([-1.2; 1.0], ceil(n/2), 1); x0 = x0(1:n);
  f = @(x) rosen(x);
  run_one(fid, ['rosenbrock_' num2str(n)], 'fminunc quasi-newton', @() fminunc(f, x0, optimoptions('fminunc','Algorithm','quasi-newton','SpecifyObjectiveGradient',true,'Display','off','MaxIterations',1000,'MaxFunctionEvaluations',1e6,'OptimalityTolerance',1e-6)), f);
  run_one(fid, ['rosenbrock_' num2str(n)], 'fmincon interior-point', @() fmincon(f, x0, [],[],[],[],[],[],[], optimoptions('fmincon','Algorithm','interior-point','SpecifyObjectiveGradient',true,'Display','off','MaxIterations',1000,'MaxFunctionEvaluations',1e6,'HessianApproximation','lbfgs')), f);
end
for n = [50 200 500]
  A = reshape(readbin(fullfile(workdir, sprintf('simplex_A_%d.f64', n))), n, 2*n)'; % row-major m-by-n
  A = reshape(readbin(fullfile(workdir, sprintf('simplex_A_%d.f64', n))), n, 2*n)';
  b = readbin(fullfile(workdir, sprintf('simplex_b_%d.f64', n)));
  f = @(x) lsq(x, A, b);
  x0 = ones(n,1)/n;
  for alg = {'interior-point','sqp'}
    opts = optimoptions('fmincon','Algorithm',alg{1},'SpecifyObjectiveGradient',true,'Display','off','MaxIterations',1000,'MaxFunctionEvaluations',1e6);
    if strcmp(alg{1},'interior-point'), opts.HessianApproximation = 'lbfgs'; end
    run_one(fid, sprintf('simplex_ls_%d', n), ['fmincon ' alg{1}], @() fmincon(f, x0, [],[], ones(1,n), 1, zeros(n,1), [], [], opts), f, ones(1,n));
  end
end
fclose(fid);
end
function [v,g] = rosen(x)
a = x(1:end-1); b = x(2:end);
v = sum((1-a).^2 + 100*(b-a.^2).^2);
if nargout > 1
  g = zeros(size(x)); g(1:end-1) = -2*(1-a) - 400*a.*(b-a.^2); g(2:end) = g(2:end) + 200*(b-a.^2);
end
end
function [v,g] = lsq(x, A, b)
r = A*x - b; v = r'*r; g = 2*(A'*r);
end
function d = readbin(p)
fid = fopen(p,'r'); d = fread(fid, inf, 'double'); fclose(fid);
end
function run_one(fid, cs, name, thunk, f, Aeq)
t0 = tic;
try
  [x,fv,flag,out] = thunk(); ms = toc(t0)*1000;
  [~,g] = f(x); viol = 0;
  if nargin > 5, viol = max(abs(sum(x)-1), max(max(-x),0)); end
  it = out.iterations; ev = out.funcCount;
  fprintf(fid, '{"lib":"matlab %s","case":"%s","ms":%g,"objective":%.10g,"iterations":%d,"evals":%d,"ok":%d,"viol":%g,"grad":%g}\n', name, cs, ms, fv, it, ev, flag>0, viol, max(abs(g)));
catch err
  fprintf(fid, '{"lib":"matlab %s","case":"%s","ms":%g,"objective":null,"iterations":0,"evals":0,"ok":0,"viol":null,"grad":null}\n', name, cs, toc(t0)*1000);
end
end
