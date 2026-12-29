function dfo_vs_global(outfile)
% fminsearch / patternsearch / ga / particleswarm on the functions of dfo_vs_global_bench.cpp, same bounds, same starting
% points (seed 900+s, uniform in the box), same budget of 20000 function evaluations, 5 repeats.
budget = 20000; kseeds = 5; fid = fopen(outfile, 'w');
F = {'rastrigin_2',2,-5.12,5.12,@(x) 10*numel(x)+sum(x.^2-10*cos(2*pi*x));
     'rastrigin_10',10,-5.12,5.12,@(x) 10*numel(x)+sum(x.^2-10*cos(2*pi*x));
     'ackley_10',10,-32.768,32.768,@ackley;
     'rosenbrock_10',10,-5,10,@(x) sum((1-x(1:end-1)).^2+100*(x(2:end)-x(1:end-1).^2).^2);
     'abs_sum_10',10,-10,10,@(x) abs(x(1)-1)+sum(abs(diff(x)));
     'sphere_30',30,-5,5,@(x) sum(x.^2)};
for k = 1:size(F,1)
  nm = F{k,1}; n = F{k,2}; lo = F{k,3}; hi = F{k,4}; f = F{k,5}; pop = 100; if n >= 30, pop = 200; end
  lb = lo*ones(1,n); ub = hi*ones(1,n);
  for s = 1:kseeds
    g = rng(900+s); x0 = lo + (hi-lo)*rand(1,n);   % MATLAB's own stream: starts differ from the C++ side, same distribution
    rng(1000+s);
    cnt = 0; ff = @(x) f(x(:)');
    t0 = tic; [~,fv,fl,out] = fminsearch(@(x) ff(x), x0, optimset('MaxFunEvals',budget,'MaxIter',1e6,'Display','off')); log1(fid,'fminsearch (unbounded)',nm,s,toc(t0),fv,out.funcCount,fl>0);
    t0 = tic; [~,fv,fl,out] = patternsearch(ff, x0, [],[],[],[], lb, ub, [], optimoptions('patternsearch','MaxFunctionEvaluations',budget,'MaxIterations',1e6,'Display','off')); log1(fid,'patternsearch',nm,s,toc(t0),fv,out.funccount,fl>0);
    t0 = tic; [~,fv,fl,out] = ga(ff, n, [],[],[],[], lb, ub, [], optimoptions('ga','PopulationSize',pop,'MaxGenerations',floor(budget/pop),'Display','off','InitialPopulationMatrix',x0)); log1(fid,'ga',nm,s,toc(t0),fv,out.funccount,fl>0);
    % releases before R2024b name the starting swarm 'InitialSwarmMatrix' where later ones say 'InitialPoints'
    try, po = optimoptions('particleswarm','SwarmSize',pop,'MaxIterations',floor(budget/pop),'MaxStallIterations',1e6,'Display','off','InitialPoints',x0); catch, po = optimoptions('particleswarm','SwarmSize',pop,'MaxIterations',floor(budget/pop),'MaxStallIterations',1e6,'Display','off','InitialSwarmMatrix',x0); end
    t0 = tic; [~,fv,fl,out] = particleswarm(ff, n, lb, ub, po); log1(fid,'particleswarm',nm,s,toc(t0),fv,out.funccount,fl>0);
  end
end
fclose(fid);
end
function v = ackley(x)
n = numel(x); v = -20*exp(-0.2*sqrt(sum(x.^2)/n)) - exp(sum(cos(2*pi*x))/n) + 20 + exp(1);
end
function log1(fid, lib, cs, s, el, fv, ev, ok)
fprintf(fid, '{"lib":"matlab %s","case":"%s","seed":%d,"ms":%g,"objective":%.10g,"evals":%d,"ok":%d}\n', lib, cs, s, el*1000, fv, ev, ok);
end
