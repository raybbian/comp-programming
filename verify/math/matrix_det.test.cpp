#define PROBLEM "https://judge.yosupo.jp/problem/matrix_det"
#include "algo/common.h"

/* #include */
#include "algo/math/matrix.h"
#include "algo/math/modint.h"

using namespace std;
using namespace algo;
using namespace math;

using mint = static_modint<998244353>;

// The size is fixed, so the n x n input sits in the top left of an identity
// of the largest size allowed, which has the same determinant.
using mat = matrix<mint, 500>;

void solve() {
    int n;
    cin >> n;
    static mat a = mat::identity();
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            cin >> a[i][j];
    cout << a.det() << '\n';
}

signed main() {
    cin.tie(nullptr)->sync_with_stdio(false);
    // int t;
    // cin >> t;
    // while (t--)
    solve();
}
