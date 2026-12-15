#define PROBLEM                                                                \
    "https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum"
#include "algo/common.h"

/* #include */
#include "algo/ds/treap.h"
#include "algo/math/modint.h"

using namespace std;
using namespace algo;
using ds::treap;

using mint = math::static_modint<998244353>;

struct affine_sum {
    using Value = mint;
    using Update = pair<mint, mint>;
    static Value op(Value a, Value b) {
        return a + b;
    }
    static Value e() {
        return 0;
    }
    static Update id() {
        return {1, 0};
    }
    static Update composition(Update f, Update g) {
        return {f.first * g.first, f.first * g.second + f.second};
    }
    static Value mapping(Update f, Value x, int len) {
        return f.first * x + f.second * len;
    }
};

void solve() {
    int n, q;
    cin >> n >> q;
    vector<mint> a(n);
    for (int i = 0; i < n; i++)
        cin >> a[i];
    treap<affine_sum> t(a);
    for (int i = 0; i < q; i++) {
        int typ;
        cin >> typ;
        if (typ == 0) {
            int p;
            mint x;
            cin >> p >> x;
            t.insert(p, x);
        } else if (typ == 1) {
            int p;
            cin >> p;
            t.erase(p);
        } else if (typ == 2) {
            int l, r;
            cin >> l >> r;
            t.reverse(l, r - 1);
        } else if (typ == 3) {
            int l, r, b, c;
            cin >> l >> r >> b >> c;
            t.apply(l, r - 1, {b, c});
        } else {
            int l, r;
            cin >> l >> r;
            cout << t.query(l, r - 1) << '\n';
        }
    }
}

signed main() {
    cin.tie(nullptr)->sync_with_stdio(false);
    // int t;
    // cin >> t;
    // while (t--)
    solve();
}
