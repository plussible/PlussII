% MATLAB fmincon (interior-point and sqp) on the problems of optima_vs_fmincon_bench.cpp: same data files, starts, bounds and tolerances.
%   matlab -batch "addpath('PlussMa/benchmarks'); optima_vs_fmincon('<dir with the dumped files>', '<output json lines file>')"
% One JSON object per line: {"lib","case","ms","objective","iterations","evals","ok","viol"}; ms is the median of reps solves after one warm-up.
% Two runs of the hs and GARCH cases: gradient not supplied (fmincon's default forward finite differences), and gradient supplied
% (the exact gradient and constraint gradients, written out by hand below, passed with SpecifyObjectiveGradient/SpecifyConstraintGradient).
% The sv cases are run with finite differences only.
function optima_vs_fmincon(work, outfile)
  out = fopen(outfile, 'w');
  quiet = {'Display', 'off', 'MaxIterations', 1000, 'MaxFunctionEvaluations', 1e6};
  algs = {'interior-point', 'sqp'};

  % ---- Hock-Schittkowski style problems (x1.. as one vector)
  P = {};
  P{end+1} = {'hs_6',  @(x)(1-x(1))^2, @(x)deal([],10*(x(2)-x(1)^2)), [],[], [-1.2 1]'};
  P{end+1} = {'hs_12', @(x)0.5*x(1)^2+x(2)^2-x(1)*x(2)-7*x(1)-7*x(2), @(x)deal(4*x(1)^2+x(2)^2-25,[]), [],[], [0 0]'};
  P{end+1} = {'hs_21', @(x)0.01*x(1)^2+x(2)^2-100, @(x)deal(10-10*x(1)+x(2),[]), [2 -50]',[50 50]', [-1 -1]'};
  P{end+1} = {'hs_26', @(x)(x(1)-x(2))^2+(x(2)-x(3))^4, @(x)deal([],x(1)*(1+x(2)^2)+x(3)^4-3), [],[], [-2.6 2 2]'};
  P{end+1} = {'hs_35', @(x)9-8*x(1)-6*x(2)-4*x(3)+2*x(1)^2+2*x(2)^2+x(3)^2+2*x(1)*x(2)+2*x(1)*x(3), @(x)deal(x(1)+x(2)+2*x(3)-3,[]), [0 0 0]',[], [0.5 0.5 0.5]'};
  P{end+1} = {'hs_71', @(x)x(1)*x(4)*(x(1)+x(2)+x(3))+x(3), @(x)deal(25-x(1)*x(2)*x(3)*x(4), sum(x.^2)-40), [1 1 1 1]',[5 5 5 5]', [1 5 5 1]'};
  for k = 1:numel(P)
    p = P{k};
    for a = 1:2
      o = optimoptions('fmincon', quiet{:}, 'Algorithm', algs{a});
      run_case(out, ['matlab fmincon ' algs{a}], p{1}, @() fmincon(p{2}, p{6}, [],[],[],[], p{4}, p{5}, p{3}, o), p{3}, 3);
    end
  end

  % ---- the same problems with the exact gradients supplied
  G = {};
  G{end+1} = {'hs_6',  @(x)deal((1-x(1))^2, [-2*(1-x(1)); 0]), @(x)deal([],10*(x(2)-x(1)^2),[],[-20*x(1); 10]), [],[], [-1.2 1]'};
  G{end+1} = {'hs_12', @(x)deal(0.5*x(1)^2+x(2)^2-x(1)*x(2)-7*x(1)-7*x(2), [x(1)-x(2)-7; 2*x(2)-x(1)-7]), @(x)deal(4*x(1)^2+x(2)^2-25,[],[8*x(1); 2*x(2)],[]), [],[], [0 0]'};
  G{end+1} = {'hs_21', @(x)deal(0.01*x(1)^2+x(2)^2-100, [0.02*x(1); 2*x(2)]), @(x)deal(10-10*x(1)+x(2),[],[-10; 1],[]), [2 -50]',[50 50]', [-1 -1]'};
  G{end+1} = {'hs_26', @(x)deal((x(1)-x(2))^2+(x(2)-x(3))^4, [2*(x(1)-x(2)); -2*(x(1)-x(2))+4*(x(2)-x(3))^3; -4*(x(2)-x(3))^3]), @(x)deal([],x(1)*(1+x(2)^2)+x(3)^4-3,[],[1+x(2)^2; 2*x(1)*x(2); 4*x(3)^3]), [],[], [-2.6 2 2]'};
  G{end+1} = {'hs_35', @(x)deal(9-8*x(1)-6*x(2)-4*x(3)+2*x(1)^2+2*x(2)^2+x(3)^2+2*x(1)*x(2)+2*x(1)*x(3), [-8+4*x(1)+2*x(2)+2*x(3); -6+4*x(2)+2*x(1); -4+2*x(3)+2*x(1)]), @(x)deal(x(1)+x(2)+2*x(3)-3,[],[1;1;2],[]), [0 0 0]',[], [0.5 0.5 0.5]'};
  G{end+1} = {'hs_71', @(x)deal(x(1)*x(4)*(x(1)+x(2)+x(3))+x(3), [x(4)*(2*x(1)+x(2)+x(3)); x(1)*x(4); x(1)*x(4)+1; x(1)*(x(1)+x(2)+x(3))]), @(x)deal(25-x(1)*x(2)*x(3)*x(4), sum(x.^2)-40, [-x(2)*x(3)*x(4); -x(1)*x(3)*x(4); -x(1)*x(2)*x(4); -x(1)*x(2)*x(3)], 2*x), [1 1 1 1]',[5 5 5 5]', [1 5 5 1]'};
  for k = 1:numel(G)
    p = G{k};
    fobj = @(x) take(p{2}, x, 2);
    fnl = @(x) take(p{3}, x, 4);
    for a = 1:2
      o = optimoptions('fmincon', quiet{:}, 'Algorithm', algs{a}, 'SpecifyObjectiveGradient', true, 'SpecifyConstraintGradient', true);
      nl = @(x) strip(fnl, x);
      run_case(out, ['matlab fmincon ' algs{a} ' gradient supplied'], p{1}, @() fmincon(fobj, p{6}, [],[],[],[], p{4}, p{5}, fnl, o), nl, 3);
    end
  end

  % ---- GARCH(1,1)
  for n = [40 200 800]
    fn = sprintf('%s/garch_%d.f64', work, n);
    r = fread(fopen(fn), Inf, 'double'); v0 = mean(r.^2);
    x0 = [max(0.05*v0, 1e-6); 0.15; 0.70]; lb = [1e-8; 0; 0]; ub = [1e30; 1; 1];
    for a = 1:2
      o = optimoptions('fmincon', 'Display', 'off', 'Algorithm', algs{a}, 'MaxIterations', 450, 'MaxFunctionEvaluations', 1e6, ...
                       'OptimalityTolerance', 1e-6, 'ConstraintTolerance', 1e-8);
      run_case(out, ['matlab fmincon ' algs{a}], sprintf('garch11_%d', n), @() fmincon(@(p) garch_nll(p, r), x0, [0 1 1], 0.999, [], [], lb, ub, [], o), [], 3);
    end
    for a = 1:2
      o = optimoptions('fmincon', 'Display', 'off', 'Algorithm', algs{a}, 'MaxIterations', 450, 'MaxFunctionEvaluations', 1e6, ...
                       'OptimalityTolerance', 1e-6, 'ConstraintTolerance', 1e-8, 'SpecifyObjectiveGradient', true);
      run_case(out, ['matlab fmincon ' algs{a} ' gradient supplied'], sprintf('garch11_%d', n), @() fmincon(@(p) garch_nll_grad(p, r), x0, [0 1 1], 0.999, [], [], lb, ub, [], o), [], 3);
    end
  end

  % ---- stochastic volatility: Kalman quasi-likelihood and particle filter
  for T = [300 1000]
    tag = num2str(T); N = 500;
    r = fread(fopen([work '/sv_r_' tag '.f64']), Inf, 'double');
    eps = reshape(fread(fopen([work '/sv_eps_' tag '.f64']), Inf, 'double'), N, T);   % file is row-major T x N
    u = fread(fopen([work '/sv_u_' tag '.f64']), Inf, 'double');
    lb = [-10; -0.99; 0.01]; ub = [10; 0.995; 2.0]; x0 = [0; 0.5; 0.5];
    for pf = [false true]
      if pf, f = @(p) sv_pf_nll(p, r, eps, u); cs = ['sv_pf_' tag]; reps = 1; maxit = 200;
      else,  f = @(p) sv_qml_nll(p, r); cs = ['sv_qml_' tag]; reps = 3; maxit = 200; end
      for a = 1:2
        o = optimoptions('fmincon', 'Display', 'off', 'Algorithm', algs{a}, 'MaxIterations', maxit, 'MaxFunctionEvaluations', 1e6, ...
                         'OptimalityTolerance', 1e-6, 'ConstraintTolerance', 1e-8, 'FiniteDifferenceStepSize', sqrt(eps_machine()) * max(abs(x0), 1));
        run_case(out, ['matlab fmincon ' algs{a}], cs, @() fmincon(f, x0, [],[],[],[], lb, ub, [], o), [], reps);
      end
    end
  end
  fclose(out);
end

function e = eps_machine(), e = 2.220446049250313e-16; end

function run_case(out, lib, cs, solve, nonl, reps)
  try
    [x, fv, flag, o] = solve(); viol = 0;
    if ~isempty(nonl), [c, ceq] = nonl(x); viol = max([0; c(:); abs(ceq(:))]); end
    t = zeros(reps, 1);
    for i = 1:reps, t0 = tic; solve(); t(i) = toc(t0) * 1e3; end
    ms = median(t); it = o.iterations; ev = o.funcCount; ok = flag > 0;
  catch err
    disp(['  ' cs ' ' lib ': ' strtok(err.message, newline)]);
    fv = NaN; ms = 0; it = 0; ev = 0; ok = false; viol = NaN;
  end
  fprintf(out, '{"lib":"%s","case":"%s","ms":%.5f,"objective":%.10g,"iterations":%d,"evals":%d,"ok":%d,"viol":%.3g}\n', lib, cs, ms, fv, it, ev, ok, viol);
end

function varargout = take(f, x, m)
  % calls f with m outputs and returns as many as were asked for
  out = cell(1, m); [out{:}] = f(x);
  varargout = out(1:max(nargout, 1));
end

function [c, ceq] = strip(f, x)
  [c, ceq] = f(x);
end

function [nll, g] = garch_nll_grad(p, r)
  d = max(1 - p(2) - p(3), 1e-8);
  v = p(1) / d;
  if 1 - p(2) - p(3) > 1e-8, dv = [1/d; p(1)/d^2; p(1)/d^2]; else, dv = [1/d; 0; 0]; end
  nll = 0; g = zeros(3, 1);
  for t = 1:numel(r)
    if t > 1, dv = [1; r(t-1)^2; 0] + p(3)*dv + [0; 0; v]; v = p(1) + p(2)*r(t-1)^2 + p(3)*v; end
    vc = min(max(v, 1e-12), 1e12);
    nll = nll + 0.5*(log(vc) + r(t)^2/vc);
    if v >= 1e-12 && v <= 1e12, g = g + 0.5*(1/vc - r(t)^2/vc^2)*dv; end
  end
end

function nll = garch_nll(p, r)
  v = p(1) / max(1 - p(2) - p(3), 1e-8); nll = 0;
  for t = 1:numel(r)
    if t > 1, v = p(1) + p(2)*r(t-1)^2 + p(3)*v; end
    vc = min(max(v, 1e-12), 1e12); nll = nll + 0.5*(log(vc) + r(t)^2/vc);
  end
end

function nll = sv_qml_nll(p, r)
  mu = p(1); phi = p(2); sg = p(3); m = -1.2703628454614782; R = pi^2 / 2;
  a = mu; P = sg^2 / (1 - phi^2); nll = 0;
  for t = 1:numel(r)
    y = log(r(t)^2 + 1e-12); F = P + R; v = y - (a + m);
    nll = nll + 0.5 * (log(2*pi*F) + v^2 / F);
    K = P / F; af = a + K*v; Pf = P*(1 - K);
    a = mu + phi*(af - mu); P = phi^2 * Pf + sg^2;
  end
end

function nll = sv_pf_nll(p, r, eps, u)
  mu = p(1); phi = p(2); sg = p(3); [N, T] = size(eps);
  h = mu + sg / sqrt(1 - phi^2) * eps(:, 1); ll = 0;
  for t = 1:T
    h = mu + phi*(h - mu) + sg*eps(:, t);
    w = exp(-0.5*h - 0.5*r(t)^2 * exp(-h)) / sqrt(2*pi); sw = sum(w);
    ll = ll + log(max(sw / N, 1e-300));
    pw = w / sw; cum = pw(1); j = 1; idx = zeros(N, 1);
    for i = 1:N
      target = u(t) / N + (i - 1) / N;
      while target > cum && j < N, j = j + 1; cum = cum + pw(j); end
      idx(i) = j;
    end
    h = h(idx);
  end
  nll = -ll;
end
