% PlussMa solvers' comparators in MATLAB (Optimization Toolbox): same data files, starts and problems as optim_vs_scipy.py.
%   matlab -batch "optim_vs_matlab('<work dir written by optim_vs_scipy.py>', '<output json lines file>')"
% Every line of the output file is one JSON object {"lib":"matlab linprog ...","case":...,"ms":...,"objective":...,"iterations":...,"ok":...}.
% ms is the median over reps solves after one warm-up solve. Default tolerances unless stated.
function optim_vs_matlab(work, outfile)
  out = fopen(outfile, 'w');
  rd = @(name) fread(fopen([work '/' name '.f64']), Inf, 'double');
  emit = @(lib, cs, ms, obj, it, ok) fprintf(out, '{"lib":"%s","case":"%s","ms":%.5f,"objective":%.10g,"iterations":%d,"ok":%d}\n', lib, cs, ms, obj, it, ok);
  quiet = {'Display', 'off'};

  % ---- linear programs
  for mn = [50 100; 200 400; 500 1000]'
    m = mn(1); n = mn(2); tag = sprintf('%dx%d', m, n);
    A = reshape(rd(['lp_' tag '_A']), n, m)'; b = rd(['lp_' tag '_b']); c = rd(['lp_' tag '_c']);
    reps = 7; if m >= 500, reps = 3; end
    for v = {{'interior-point', 'matlab linprog interior-point', 'lp_ipm_'}, {'dual-simplex-highs', 'matlab linprog dual-simplex', 'lp_simplex_'}}
      alg = v{1}{1};
      try
        opts = optimoptions('linprog', 'Algorithm', alg, quiet{:});
      catch
        % releases before R2024a have no 'dual-simplex-highs': their 'dual-simplex' is the nearest algorithm
        alg = 'dual-simplex'; opts = optimoptions('linprog', 'Algorithm', alg, quiet{:});
      end
      f = @() linprog(c, A, b, [], [], zeros(n,1), 10*ones(n,1), opts);
      [~, fv, flag, o] = f(); it = 0; if isfield(o, 'iterations'), it = o.iterations; end
      emit(v{1}{2}, [v{1}{3} tag], med(f, reps), fv, it, flag == 1);
    end
  end

  % ---- knapsack MILP
  for n = [24 40]
    c = rd(sprintf('milp_%d_c', n)); a = rd(sprintf('milp_%d_a', n))'; b = rd(sprintf('milp_%d_b', n));
    opts = optimoptions('intlinprog', quiet{:});
    f = @() intlinprog(c, 1:n, a, b, [], [], zeros(n,1), ones(n,1), opts);
    [~, fv, flag, o] = f();
    emit('matlab intlinprog', sprintf('milp_knapsack_%d', n), med(f, 5), fv, 0, flag == 1);
  end

  % ---- quadratic programs
  for n = [50 200]
    P = reshape(rd(sprintf('qp_%d_P', n)), n, n)'; q = rd(sprintf('qp_%d_q', n));
    qo = optimoptions('quadprog', quiet{:}); reps = 15; if n >= 200, reps = 5; end
    f = @() quadprog(P, q, [], [], [], [], -ones(n,1), ones(n,1), [], qo);
    [~, fv, flag, o] = f(); emit('matlab quadprog', sprintf('qp_box_%d', n), med(f, reps), fv, o.iterations, flag == 1);
    f = @() quadprog(P, q, [], [], ones(1,n), 1, zeros(n,1), [], [], qo);
    [~, fv, flag, o] = f(); emit('matlab quadprog', sprintf('qp_simplex_%d', n), med(f, reps), fv, o.iterations, flag == 1);
  end

  % ---- roots: x^3 - x - k = 0
  for lanes = [1 1000 100000]
    k = 0.5 + 500 * (0:lanes-1)' / max(1, lanes-1); tag = num2str(lanes);
    if lanes <= 1000, fz = @() fzloop(k); r = fz(); ms = med(fz, 20);
    else, t0 = tic; r = fzloop(k); ms = toc(t0) * 1e3; end
    emit('matlab fzero loop', ['roots_illinois_' tag], ms, max(abs(r.^3 - r - k)), 0, true);
    fo = optimoptions('fsolve', quiet{:}, 'SpecifyObjectiveGradient', true, 'FunctionTolerance', 1e-12, 'StepTolerance', 1e-12);
    fs = @() fsolve(@(x) rootfun(x, k), 5 * ones(lanes, 1), fo);
    [r, ~, flag, o] = fs(); reps = 20; if lanes >= 100000, reps = 3; end
    emit('matlab fsolve (sparse Jacobian)', ['roots_newton_' tag], med(fs, reps), max(abs(r.^3 - r - k)), o.iterations, flag > 0);
  end

  % ---- Rosenbrock
  for n = [10 100]
    x0 = ones(n, 1); x0(1:2:end) = -1.2;
    uo = optimoptions('fminunc', quiet{:}, 'Algorithm', 'quasi-newton', 'SpecifyObjectiveGradient', true, 'MaxIterations', 2000, 'MaxFunctionEvaluations', 1e6);
    f = @() fminunc(@rosen, x0, uo); [~, fv, flag, o] = f();
    emit('matlab fminunc quasi-newton', sprintf('rosenbrock_septima_lbfgs_%d', n), med(f, 7), fv, o.iterations, flag > 0);
    for alg = {'sqp', 'interior-point'}
      co = optimoptions('fmincon', quiet{:}, 'Algorithm', alg{1}, 'SpecifyObjectiveGradient', true, 'MaxIterations', 2000, 'MaxFunctionEvaluations', 1e6);
      f = @() fmincon(@rosen, x0, [], [], [], [], [], [], [], co); [~, fv, flag, o] = f();
      emit(['matlab fmincon ' alg{1}], sprintf('rosenbrock_optima_%d', n), med(f, 5), fv, o.iterations, flag > 0);
    end
  end

  % ---- ball-constrained quadratic
  t = ((1:10)' ) / 5;
  for alg = {'sqp', 'interior-point'}
    co = optimoptions('fmincon', quiet{:}, 'Algorithm', alg{1}, 'SpecifyObjectiveGradient', true, 'SpecifyConstraintGradient', true);
    f = @() fmincon(@(x) ballobj(x, t), zeros(10,1), [], [], [], [], [], [], @ballcon, co);
    [~, fv, flag, o] = f(); emit(['matlab fmincon ' alg{1}], 'ball_constrained_10_optima', med(f, 7), fv, o.iterations, flag > 0);
  end

  % ---- GARCH(1,1) negative log-likelihood on the data dumped by garch_dump (when present)
  for n = [40 200 800]
    fn = sprintf('%s/garch_%d.f64', work, n);
    if ~isfile(fn), continue; end
    r = fread(fopen(fn), Inf, 'double'); v0 = var(r, 1);
    x0 = [max(0.05*v0, 1e-6); 0.15; 0.70]; lb = [1e-8; 0; 0]; ub = [inf; 1; 1]; Aineq = [0 1 1]; bineq = 0.999;
    for alg = {'sqp', 'interior-point'}
      co = optimoptions('fmincon', quiet{:}, 'Algorithm', alg{1}, 'MaxIterations', 450, 'MaxFunctionEvaluations', 1e5, 'OptimalityTolerance', 1e-6, 'ConstraintTolerance', 1e-8);
      f = @() fmincon(@(p) garch_nll(p, r), x0, Aineq, bineq, [], [], lb, ub, [], co);
      [x, fv, flag, o] = f();
      emit(['matlab fmincon ' alg{1}], sprintf('garch11_%d', n), med(f, 3), fv, o.iterations, flag > 0);
    end
  end
  fclose(out);
end

function ms = med(f, reps)
  f(); t = zeros(reps, 1);
  for i = 1:reps, t0 = tic; f(); t(i) = toc(t0) * 1e3; end
  ms = median(t);
end

function r = fzloop(k)
  r = zeros(numel(k), 1); o = optimset('TolX', 1e-12);
  for i = 1:numel(k), r(i) = fzero(@(x) x^3 - x - k(i), [1 10], o); end
end

function [f, J] = rootfun(x, k)
  f = x.^3 - x - k;
  if nargout > 1, J = spdiags(3*x.^2 - 1, 0, numel(x), numel(x)); end
end

function [f, g] = rosen(x)
  f = sum(100*(x(2:end) - x(1:end-1).^2).^2 + (1 - x(1:end-1)).^2);
  if nargout > 1
    g = zeros(size(x));
    g(1:end-1) = -400*x(1:end-1).*(x(2:end) - x(1:end-1).^2) - 2*(1 - x(1:end-1));
    g(2:end) = g(2:end) + 200*(x(2:end) - x(1:end-1).^2);
  end
end

function nll = garch_nll(p, r)
  v = p(1) / max(1 - p(2) - p(3), 1e-8); nll = 0;
  for t = 1:numel(r)
    if t > 1, v = p(1) + p(2)*r(t-1)^2 + p(3)*v; end
    vc = min(max(v, 1e-12), 1e12); nll = nll + 0.5*(log(vc) + r(t)^2/vc);
  end
end

function [f, g] = ballobj(x, t)
  f = sum((x - t).^2); if nargout > 1, g = 2*(x - t); end
end

function [c, ceq, gc, gceq] = ballcon(x)
  c = x'*x - 1; ceq = []; gc = 2*x; gceq = [];
end
