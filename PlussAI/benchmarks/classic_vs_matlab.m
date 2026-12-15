% MATLAB (Statistics and Machine Learning Toolbox) comparators for the classic models, on the data files written by
% classic_vs_sklearn.py.   matlab -batch "classic_vs_matlab('<work dir>', '<output json lines file>')"
% Each line: {"lib":"matlab","case":..,"fit_ms":..,"predict_ms":..,"score":..,"measure":".."}. Times are medians of repeated
% fits and predicts after one warm-up; scores use the same formulas as classic_vs_sklearn.py. Defaults unless stated.
function classic_vs_matlab(work, outfile)
  out = fopen(outfile, 'w'); d = 20;
  ld = @(name, cols) reshape(fread(fopen([work '/' name '.f64']), Inf, 'double'), cols, [])';
  lv = @(name) fread(fopen([work '/' name '.f64']), Inf, 'double');
  emit = @(cs, fit, pr, sc, me) fprintf(out, '{"lib":"matlab","case":"%s","fit_ms":%.4f,"predict_ms":%.4f,"score":%.8g,"measure":"%s"}\n', cs, fit, pr, sc, me);
  R = struct('X', ld('reg_Xtr', d), 'y', lv('reg_ytr'), 'Xt', ld('reg_Xte', d), 'yt', lv('reg_yte'));
  C = struct('X', ld('clf_Xtr', d), 'y', lv('clf_ytr'), 'Xt', ld('clf_Xte', d), 'yt', lv('clf_yte'));
  S = struct('X', ld('small_Xtr', d), 'y', lv('small_ytr'), 'Xt', ld('small_Xte', d), 'yt', lv('small_yte'));
  r2 = @(y, p) 1 - sum((y - p).^2) / sum((y - mean(y)).^2);
  acc = @(y, p) mean(y == round(p));

  % supervised: model = mk(data); prediction = pr(model, data)
  sup = {
    'linear_reg', R, 7, @(D) fitlm(D.X, D.y), @(m, D) predict(m, D.Xt), r2, 'test R2'
    'logistic_clf', C, 5, @(D) fitglm(D.X, D.y, 'Distribution', 'binomial'), @(m, D) predict(m, D.Xt) > 0.5, acc, 'test accuracy'
    'tree_clf', C, 5, @(D) fitctree(D.X, D.y), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'tree_reg', R, 5, @(D) fitrtree(D.X, D.y), @(m, D) predict(m, D.Xt), r2, 'test R2'
    'forest_clf', C, 3, @(D) fitcensemble(D.X, D.y, 'Method', 'Bag', 'NumLearningCycles', 100, 'Learners', templateTree('NumVariablesToSample', 'all')), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'forest_reg', R, 3, @(D) fitrensemble(D.X, D.y, 'Method', 'Bag', 'NumLearningCycles', 100, 'Learners', templateTree('NumVariablesToSample', 'all')), @(m, D) predict(m, D.Xt), r2, 'test R2'
    'boost_clf', C, 3, @(D) fitcensemble(D.X, D.y, 'Method', 'LogitBoost', 'NumLearningCycles', 100, 'LearnRate', 0.1), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'boost_reg', R, 3, @(D) fitrensemble(D.X, D.y, 'Method', 'LSBoost', 'NumLearningCycles', 100, 'LearnRate', 0.1), @(m, D) predict(m, D.Xt), r2, 'test R2'
    'adaboost_clf', C, 3, @(D) fitcensemble(D.X, D.y, 'Method', 'AdaBoostM1', 'NumLearningCycles', 50), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'bagging_clf', C, 3, @(D) fitcensemble(D.X, D.y, 'Method', 'Bag', 'NumLearningCycles', 50, 'Learners', templateTree('NumVariablesToSample', 'all')), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'knn_clf', C, 5, @(D) fitcknn(D.X, D.y, 'NumNeighbors', 5, 'Standardize', true), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'bayes_clf', C, 7, @(D) fitcnb(D.X, D.y), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
    'svm_clf', S, 3, @(D) fitcsvm(D.X, D.y, 'KernelFunction', 'rbf', 'KernelScale', 'auto', 'Standardize', false), @(m, D) predict(m, D.Xt), acc, 'test accuracy'
  };
  for i = 1:size(sup, 1)
    [cs, D, reps, mk, pr, sc, me] = sup{i, :};
    m = mk(D); p = pr(m, D);
    emit(cs, medt(@() mk(D), reps), medt(@() pr(m, D), reps), sc(D.yt, double(p)), me);
  end

  % k-means on the blobs: score is the within-cluster sum of squares from the labels
  B = ld('blobs_Xtr', 10);
  km = @() kmeans(B, 8, 'Replicates', 4, 'MaxIter', 300);
  lab = km(); inert = 0; for k = 1:8, z = B(lab == k, :); inert = inert + sum((z - mean(z, 1)).^2, 'all'); end
  emit('kmeans', medt(km, 5), medt(@() kmeans(B, 8, 'MaxIter', 1, 'Start', B(1:8, :)), 5), inert, 'inertia (lower is better)');

  % PCA with 5 components: score is the share of variance kept
  Xp = C.X; pc = @() pca(Xp, 'NumComponents', 5);
  [co, sco] = pc(); emit('pca', medt(pc, 5), medt(@() (Xp - mean(Xp, 1)) * co, 5), sum(var(sco)) / sum(var(Xp)), 'variance kept by 5 components');

  % preprocessing: fit time is the scaling call (MATLAB has no separate fit step); score 0 = matches by construction
  P = ld('prep_Xtr', 12);
  emit('standard_scaler', medt(@() normalize(P, 'zscore'), 7), medt(@() normalize(P, 'zscore'), 7), 0, 'fit and transform are one call');
  emit('minmax_scaler', medt(@() normalize(P, 'range'), 7), medt(@() normalize(P, 'range'), 7), 0, 'fit and transform are one call');
  fclose(out);
end
function ms = medt(f, reps)
  f(); t = zeros(reps, 1);
  for i = 1:reps, t0 = tic; f(); t(i) = toc(t0) * 1e3; end
  ms = median(t);
end
