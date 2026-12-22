function [f, g] = nll_grad(name, p, y)
% Negative Gaussian log-likelihood of the three conditional-variance models and its exact gradient, by propagating the
% derivative of every state through the recursion (forward mode written out by hand). f is NaN where the variance leaves (0, inf).
n = numel(y); h = var(y); c = 0.5*log(2*pi); np = numel(p);
E = eye(np); dh = zeros(1,np);
f = 0; g = zeros(1,np);
switch name
  case 'ngarch'
    om=p(1); al=p(2); ph=p(3); la=p(4); gg=p(5);
    [z, dz] = shock(y(1), h, dh, la, E(4,:));
    [f, g] = acc(f, g, h, dh, z, dz, c);
    for j = 2:n
      q = z^2+2*z*gg-1; dq = (2*z+2*gg)*dz + 2*z*E(5,:);
      dh = (1-ph)*E(1,:) + (h-om)*E(3,:) + ph*dh + h*q*E(2,:) + al*(q*dh + h*dq);
      h = om+ph*(h-om)+al*h*q;
      if ~(h > 0), f = NaN; g(:) = NaN; return; end
      [z, dz] = shock(y(j), h, dh, la, E(4,:));
      [f, g] = acc(f, g, h, dh, z, dz, c);
    end
  case 'cngarch'
    om=p(1); al=p(2); ph=p(3); la=p(4); g1=p(5); g2=p(6); p1=p(7); rho=p(8);
    qv = h; dqv = dh;
    [z, dz] = shock(y(1), h, dh, la, E(4,:));
    [f, g] = acc(f, g, h, dh, z, dz, c);
    for j = 2:n
      r2 = z^2+2*z*g2-1; dr2 = (2*z+2*g2)*dz + 2*z*E(6,:);
      r1 = z^2+2*z*g1-1; dr1 = (2*z+2*g1)*dz + 2*z*E(5,:);
      qn = om+rho*(qv-om)+p1*h*r2;
      dqn = (1-rho)*E(1,:) + (qv-om)*E(8,:) + rho*dqv + h*r2*E(7,:) + p1*(r2*dh + h*dr2);
      hn = qn+ph*(h-qv)+al*h*r1;
      dhn = dqn + (h-qv)*E(3,:) + ph*(dh-dqv) + h*r1*E(2,:) + al*(r1*dh + h*dr1);
      qv = qn; dqv = dqn; h = hn; dh = dhn;
      if ~(h > 0), f = NaN; g(:) = NaN; return; end
      [z, dz] = shock(y(j), h, dh, la, E(4,:));
      [f, g] = acc(f, g, h, dh, z, dz, c);
    end
  case 'tvp'
    Wx1=p(1); Wx2=p(2); Wx3=p(3); Wh=p(4); bx=p(5); bh=p(6); fw=p(7); fb=p(8); al=p(9); ph=p(10); la=p(11); gg=p(12);
    om = fb; dom = E(8,:); hs = 0; dhs = zeros(1,np);
    [z, dz] = shock(y(1), h, dh, la, E(11,:));
    [f, g] = acc(f, g, h, dh, z, dz, c);
    for j = 2:n
      a = Wx1*om + Wx2*y(j-1) + Wx3*h + bx + Wh*hs + bh;
      da = om*E(1,:) + y(j-1)*E(2,:) + h*E(3,:) + E(5,:) + hs*E(4,:) + E(6,:) + Wx1*dom + Wx3*dh + Wh*dhs;
      hs = tanh(a); dhs = (1-hs^2)*da;
      u = fw*hs + fb; du = hs*E(7,:) + E(8,:) + fw*dhs;
      om = abs(u); dom = sign(u)*du;
      q = z^2+2*z*gg-1; dq = (2*z+2*gg)*dz + 2*z*E(12,:);
      dh = (1-ph)*dom + (h-om)*E(10,:) + ph*dh + h*q*E(9,:) + al*(q*dh + h*dq);
      h = om+ph*(h-om)+al*h*q;
      if ~(h > 0), f = NaN; g(:) = NaN; return; end
      [z, dz] = shock(y(j), h, dh, la, E(11,:));
      [f, g] = acc(f, g, h, dh, z, dz, c);
    end
end
end

function [z, dz] = shock(yj, h, dh, la, Ela)
s = sqrt(h);
z = yj/s + 0.5*s - la;
dz = (-0.5*yj*h^-1.5 + 0.25/s)*dh - Ela;
end

function [f, g] = acc(f, g, h, dh, z, dz, c)
f = f + c + 0.5*log(h) + 0.5*z^2;
g = g + 0.5*dh/h + z*dz;
end
