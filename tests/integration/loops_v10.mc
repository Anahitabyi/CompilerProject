void demo() {
    int i = 0;
    int a[1] = {0};
    for (; i < 2; ++i) print(i);
    for (; i > 0; --i) { print(i); }
    for (; a[0] < 2; a[0]++) print(a[0]);
    for (;;) { break; }
    if (true)
        while (i < 1)
            if (i == 0) i++;
            else i = 1;
}