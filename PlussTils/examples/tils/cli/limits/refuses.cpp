// A program that must refuse a negative size.
int main() {
  const int size = -1;
  return size < 0 ? 1 : 0;
}
