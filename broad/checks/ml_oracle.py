import os
import pandas as pd, numpy as np
from sklearn.linear_model import LinearRegression
from sklearn.ensemble import RandomForestRegressor
from sklearn.model_selection import train_test_split
d = pd.read_csv(os.path.join(os.environ["BROAD_DATA"], "housing.csv"))
y = d.pop("median_house_value")
d["total_bedrooms"] = d.total_bedrooms.fillna(d.total_bedrooms.median())
X = pd.get_dummies(d, columns=["ocean_proximity"]).astype(float)
print("OLS in-sample R2 (median fill)", LinearRegression().fit(X, y).score(X, y))
d["total_bedrooms"] = d.total_bedrooms  # mean-fill variant
Xtr, Xte, ytr, yte = train_test_split(X, y, test_size=0.25, random_state=7)
print("forest held-out R2", RandomForestRegressor(60, max_samples=0.85, n_jobs=-1, random_state=1).fit(Xtr, ytr).score(Xte, yte))
