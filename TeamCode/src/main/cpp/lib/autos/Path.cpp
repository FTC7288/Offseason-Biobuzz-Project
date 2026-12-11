#include "Path.h"

double Path::binomial(int n, int k)
{
    if (k < 0 || k > n) return 0;
    if (k == 0 || k == n) return 1;
    if (k > n / 2) k = n - k;

    double result = 1;
    for (int i = 1; i <= k; ++i) {
        result *= (static_cast<double>(n - k + i) / i);
    }
    return result;
}
