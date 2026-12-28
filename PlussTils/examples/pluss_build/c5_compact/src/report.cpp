int square(int);
int total(int count) {
  int sum = 0;
  for (int side = 1; side <= count; ++side) sum += square(side);
  return sum;
}
