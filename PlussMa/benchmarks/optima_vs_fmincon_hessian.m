% MATLAB fmincon interior-point on five Hock-Schittkowski problems, with the exact gradients supplied and then the exact Hessian of
% the Lagrangian supplied too (HessianFcn). Matches optima_vs_fmincon_hessian_bench.cpp. One JSON object per line.
%   matlab -batch "addpath('PlussMa/benchmarks'); optima_vs_fmincon_hessian('<output file>')"
function optima_vs_fmincon_hessian(outfile)
  out = fopen(outfile, 'w');
  G = {};
  G{end+1} = {'hs_6',  @(x)deal((1-x(1))^2, [-2*(1-x(1)); 0]), @(x)deal([],10*(x(2)-x(1)^2),[],[-20*x(1); 10]), ...
              @(x,l) [2 0; 0 0] + l.eqnonlin(1)*[-20 0; 0 0], [],[], [-1.2 1]'};
  G{end+1} = {'hs_12', @(x)deal(0.5*x(1)^2+x(2)^2-x(1)*x(2)-7*x(1)-7*x(2), [x(1)-x(2)-7; 2*x(2)-x(1)-7]), @(x)deal(4*x(1)^2+x(2)^2-25,[],[8*x(1); 2*x(2)],[]), ...
              @(x,l) [1 -1; -1 2] + l.ineqnonlin(1)*[8 0; 0 2], [],[], [0 0]'};
  G{end+1} = {'hs_21', @(x)deal(0.01*x(1)^2+x(2)^2-100, [0.02*x(1); 2*x(2)]), @(x)deal(10-10*x(1)+x(2),[],[-10; 1],[]), ...
              @(x,l) diag([0.02 2]), [2 -50]',[50 50]', [-1 -1]'};
  G{end+1} = {'hs_26', @(x)deal((x(1)-x(2))^2+(x(2)-x(3))^4, [2*(x(1)-x(2)); -2*(x(1)-x(2))+4*(x(2)-x(3))^3; -4*(x(2)-x(3))^3]), ...
              @(x)deal([],x(1)*(1+x(2)^2)+x(3)^4-3,[],[1+x(2)^2; 2*x(1)*x(2); 4*x(3)^3]), ...
              @(x,l) hs26_h(x,l), [],[], [-2.6 2 2]'};
  G{end+1} = {'hs_35', @(x)deal(9-8*x(1)-6*x(2)-4*x(3)+2*x(1)^2+2*x(2)^2+x(3)^2+2*x(1)*x(2)+2*x(1)*x(3), [-8+4*x(1)+2*x(2)+2*x(3); -6+4*x(2)+2*x(1); -4+2*x(3)+2*x(1)]), ...
              @(x)deal(x(1)+x(2)+2*x(3)-3,[],[1;1;2],[]), @(x,l) [4 2 2; 2 4 0; 2 0 2], [0 0 0]',[], [0.5 0.5 0.5]'};
  for k = 1:numel(G)
    p = G{k};
    for withH = [false true]
      args = {'Display','off','MaxIterations',1000,'MaxFunctionEvaluations',1e6,'Algorithm','interior-point', ...
              'SpecifyObjectiveGradient',true,'SpecifyConstraintGradient',true};
      if withH, args = [args {'HessianFcn', p{4}}]; end
      o = optimoptions('fmincon', args{:});
      name = 'matlab fmincon interior-point (gradient supplied)'; if withH, name = 'matlab fmincon interior-point (gradient and Hessian supplied)'; end
      t = zeros(1,4);
      for r = 0:3
        t0 = tic;
        [x, f, flag, op] = fmincon(@(x) tk(p{2}, x), p{7}, [],[],[],[], p{5}, p{6}, p{3}, o);
        if r > 0, t(r) = toc(t0)*1000; end
      end
      [c, ceq] = nl2(p{3}, x); v = max([0; c(:); abs(ceq(:))]);
      fprintf(out, '{"lib":"%s","case":"%s","ms":%.5f,"objective":%.10g,"iterations":%d,"evals":%d,"ok":%d,"viol":%.3g}\n', ...
              name, p{1}, median(t(1:3)), f, op.iterations, op.funcCount, flag > 0, v);
    end
  end
  fclose(out);
end
function [f, g] = tk(fn, x), [f, g] = fn(x); end
function H = hs26_h(x, l)
  d = x(2)-x(3);
  H = [2 -2 0; -2 2+12*d^2 -12*d^2; 0 -12*d^2 12*d^2] + l.eqnonlin(1)*[0 2*x(2) 0; 2*x(2) 2*x(1) 0; 0 0 12*x(3)^2];
end
function [c, ceq] = nl2(fn, x)
  [c, ceq, ~, ~] = fn(x);
end
