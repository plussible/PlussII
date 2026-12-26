import os
import pandas as pd, numpy as np, torch
torch.manual_seed(0)
d = pd.read_csv(os.path.join(os.environ["BROAD_DATA"], "housing.csv"))
f = ["longitude","latitude","housing_median_age","total_rooms","total_bedrooms","population","households","median_income"]
X = d[f].copy(); X = X.fillna(X.mean()); X = (X - X.mean()) / X.std()
y = d.median_house_value.values / 1e5
print("mean predictor mse", ((y - y.mean()) ** 2).mean())
Xt = torch.tensor(X.values, dtype=torch.float32); yt = torch.tensor(y, dtype=torch.float32).reshape(-1, 1)
m = torch.nn.Sequential(torch.nn.Linear(8, 32), torch.nn.ReLU(), torch.nn.Linear(32, 16), torch.nn.ReLU(), torch.nn.Linear(16, 1))
opt = torch.optim.Adam(m.parameters(), lr=0.01)
for e in range(300):
    loss = ((m(Xt) - yt) ** 2).mean(); opt.zero_grad(); loss.backward(); opt.step()
    if e in (0, 99, 299): print(e + 1, loss.item())
