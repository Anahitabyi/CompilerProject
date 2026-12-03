// recursion + arrays + loops
int fact(int n) {
    if (n <= 1) { return 1; }
    return n * fact(n - 1);
}

final int SIZE = 3;
int a[3] = {1, 2, 3};

void main() {
    int i = 0;
    for (int k = 0; k < 3; k++) {
        a[k] = a[k] * 2;
    }
    while (i < 3) { i++; }
    if (i == 3) print(fact(5)); else print(0);
}
