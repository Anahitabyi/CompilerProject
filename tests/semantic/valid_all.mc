// Valid program: globals, final, recursion, arrays, for, while, break, bool logic
int g = 10;
final int LIMIT = 5;

int fact(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * fact(n - 1);
}

bool isEven(int n) {
    return n % 2 == 0;
}

void main() {
    int a[3] = {1, 2, 3};
    int sum = 0;
    for (int i = 0; i < 3; i++) {
        sum = sum + a[i];
    }
    while (sum > 0) {
        sum = sum - 1;
        if (sum == 2) {
            break;
        }
    }
    bool ok = isEven(g) and not (sum > LIMIT);
    print(fact(5));
    print(ok);
}
