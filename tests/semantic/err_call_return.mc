int sq(int x) {
    return x * x;
}
void noop() {
    return 1;
}
int bad() {
    return;
}
void main() {
    int r = sq(true);
    int s = sq(1, 2);
    int t = noop();
    int u = missing(3);
}
