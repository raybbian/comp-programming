#pragma once
#include "algo/common.h"
#include "algo/ds/lazy.h"
#include "algo/utils/rng.h"

namespace algo::ds {

// lazy_segtree that can also insert, erase, reverse and cut, O(log n)
// expected each. 0-indexed, inclusive. Takes the same policies, or a plain
// monoid (then no apply). Moves, but does not copy.
//   treap<add_sum<int64_t>> t(a);
//   t.insert(p, x);                // x becomes a[p]
//   t.erase(l, r);                 // or t.erase(p)
//   t.reverse(l, r);
//   t.apply(l, r, 5);              // a[l..r] += 5
//   t.query(l, r);                 // a[l] + ... + a[r]
//   auto u = t.cut(l, r);          // a[l..r] as its own treap
//   t.insert(p, std::move(u));     // and back in, starting at a[p]
//
// Kept sorted, it is a multiset:
//   t.insert(t.lower_bound(x), x);
//   t.get(k);                          // k-th smallest
//   t.query(0, t.lower_bound(x) - 1);  // sum of values < x
template <typename P>
struct treap {
    using Value = typename P::Value;
    static constexpr bool lazy = requires { typename P::Update; };
    struct none {
        using Update = none;
    };
    using Update = typename std::conditional_t<lazy, P, none>::Update;

    treap() = default;
    // Filled with e().
    explicit treap(int n) : treap(std::vector<Value>(n, P::e())) {
    }
    treap(const std::vector<Value> &a) {
        std::vector<node *> spine;
        for (const Value &x : a) {
            node *k = new node(x), *last = nullptr;
            while (!spine.empty() && spine.back()->pri < k->pri) {
                pull(last = spine.back());
                spine.pop_back();
            }
            k->c[0] = last;
            if (!spine.empty()) spine.back()->c[1] = k;
            spine.push_back(k);
        }
        for (; !spine.empty(); spine.pop_back())
            pull(root = spine.back());
    }
    treap(treap &&o) : root(std::exchange(o.root, nullptr)) {
    }
    treap &operator=(treap o) {
        std::swap(root, o.root);
        return *this;
    }
    ~treap() {
        drop(root);
    }
    int size() const {
        return cnt(root);
    }
    bool empty() const {
        return !root;
    }
    void clear() {
        drop(std::exchange(root, nullptr));
    }
    Value get(int p) const {
        assert(0 <= p && p < size());
        for (node *k = root;;) {
            push(k);
            int ls = cnt(k->c[0]);
            if (p == ls) return k->v;
            if (p < ls) {
                k = k->c[0];
            } else {
                p -= ls + 1, k = k->c[1];
            }
        }
    }
    void set(int p, Value x) {
        with_range(p, p, [&](node *b) {
            b->v = x;
            pull(b);
        });
    }
    void insert(int p, Value x) {
        assert(0 <= p && p <= size());
        auto [a, b] = split(root, p);
        root = merge(merge(a, new node(x)), b);
    }
    void insert(int p, treap o) {
        assert(0 <= p && p <= size());
        auto [a, b] = split(root, p);
        root = merge(merge(a, std::exchange(o.root, nullptr)), b);
    }
    void erase(int p) {
        erase(p, p);
    }
    void erase(int l, int r) {
        cut(l, r);
    }
    treap cut(int l, int r) {
        treap res;
        with_range(l, r,
                   [&](node *&b) { res.root = std::exchange(b, nullptr); });
        return res;
    }
    void reverse(int l, int r) {
        with_range(l, r, [&](node *b) { flip(b); });
    }
    Value query(int l, int r) {
        Value res = P::e();
        with_range(l, r, [&](node *b) { res = b->agg; });
        return res;
    }
    Value all() const {
        return root ? root->agg : P::e();
    }
    void apply(int l, int r, Update f)
        requires lazy
    {
        with_range(l, r, [&](node *b) { all_apply(b, f); });
    }
    // Largest r with g(query(l, r - 1)) true. Needs g(e()) and g monotone.
    template <typename G>
    int max_right(int l, G g) {
        assert(0 <= l && l <= size());
        assert(g(P::e()));
        auto [a, b] = split(root, l);
        int res = l + walk(b, 0, g);
        root = merge(a, b);
        return res;
    }
    // Smallest l with g(query(l, r)) true.
    template <typename G>
    int min_left(int r, G g) {
        assert(-1 <= r && r < size());
        assert(g(P::e()));
        auto [a, b] = split(root, r + 1);
        int res = r + 1 - walk(a, 1, g);
        root = merge(a, b);
        return res;
    }
    // First position whose value fails g, else size(). Needs the values that
    // pass g to all come before the ones that fail.
    template <typename G>
    int partition_point(G g) const {
        int res = 0;
        for (node *k = root; k;) {
            push(k);
            if (g(k->v)) {
                res += cnt(k->c[0]) + 1, k = k->c[1];
            } else {
                k = k->c[0];
            }
        }
        return res;
    }
    // Number of values < x, when sorted.
    int lower_bound(const Value &x) const {
        return partition_point([&](const Value &v) { return v < x; });
    }
    // Number of values <= x, when sorted.
    int upper_bound(const Value &x) const {
        return partition_point([&](const Value &v) { return !(x < v); });
    }
    std::vector<Value> values() const {
        std::vector<Value> res;
        res.reserve(size());
        auto dfs = [&](auto &self, node *k) -> void {
            if (!k) return;
            push(k);
            self(self, k->c[0]);
            res.push_back(k->v);
            self(self, k->c[1]);
        };
        dfs(dfs, root);
        return res;
    }
    friend std::ostream &operator<<(std::ostream &os, const treap &t) {
        os << "[";
        bool first = true;
        for (const Value &x : t.values()) {
            if (!first) os << ", ";
            first = false;
            os << x;
        }
        return os << "]";
    }

private:
    // agg is op over the subtree left to right, ragg right to left. rev and lz
    // (if pend) are pending for the children.
    struct node {
        Value v, agg, ragg;
        [[no_unique_address]] Update lz{};
        node *c[2] = {nullptr, nullptr};
        int sz = 1;
        uint32_t pri = (uint32_t)random::rng();
        bool rev = false, pend = false;
        node(const Value &x) : v(x), agg(x), ragg(x) {
        }
    };
    node *root = nullptr;

    static int cnt(node *k) {
        return k ? k->sz : 0;
    }
    static void drop(node *k) {
        if (!k) return;
        drop(k->c[0]);
        drop(k->c[1]);
        delete k;
    }
    static void pull(node *k) {
        k->sz = 1, k->agg = k->ragg = k->v;
        if (node *l = k->c[0]) {
            k->sz += l->sz;
            k->agg = P::op(l->agg, k->agg);
            k->ragg = P::op(k->ragg, l->ragg);
        }
        if (node *r = k->c[1]) {
            k->sz += r->sz;
            k->agg = P::op(k->agg, r->agg);
            k->ragg = P::op(r->ragg, k->ragg);
        }
    }
    static void flip(node *k) {
        if (!k) return;
        std::swap(k->c[0], k->c[1]);
        std::swap(k->agg, k->ragg);
        k->rev ^= 1;
    }
    static void all_apply(node *k, const Update &f) {
        if (!k) return;
        if constexpr (requires { P::mapping(f, k->v, k->sz); }) {
            k->v = P::mapping(f, k->v, 1);
            k->agg = P::mapping(f, k->agg, k->sz);
            k->ragg = P::mapping(f, k->ragg, k->sz);
        } else {
            k->v = P::mapping(f, k->v);
            k->agg = P::mapping(f, k->agg);
            k->ragg = P::mapping(f, k->ragg);
        }
        k->lz = k->pend ? P::composition(f, k->lz) : f;
        k->pend = true;
    }
    static void push(node *k) {
        if (k->rev) {
            flip(k->c[0]), flip(k->c[1]);
            k->rev = false;
        }
        if constexpr (lazy) {
            if (k->pend) {
                all_apply(k->c[0], k->lz), all_apply(k->c[1], k->lz);
                k->pend = false;
            }
        }
    }
    // The first n cells of k, and the rest.
    static std::pair<node *, node *> split(node *k, int n) {
        if (!k) return {nullptr, nullptr};
        push(k);
        int ls = cnt(k->c[0]);
        if (n <= ls) {
            auto [a, b] = split(k->c[0], n);
            k->c[0] = b;
            pull(k);
            return {a, k};
        }
        auto [a, b] = split(k->c[1], n - ls - 1);
        k->c[1] = a;
        pull(k);
        return {k, b};
    }
    static node *merge(node *a, node *b) {
        if (!a || !b) return a ? a : b;
        if (a->pri > b->pri) {
            push(a);
            a->c[1] = merge(a->c[1], b);
            pull(a);
            return a;
        }
        push(b);
        b->c[0] = merge(a, b->c[0]);
        pull(b);
        return b;
    }
    template <typename F>
    void with_range(int l, int r, F f) {
        assert(0 <= l && r < size());
        if (l > r) return;
        auto [a, bc] = split(root, l);
        auto [b, c] = split(bc, r - l + 1);
        f(b);
        root = merge(merge(a, b), c);
    }
    // Cells of k that keep g true, taken from the left (d = 0) or right end.
    template <typename G>
    static int walk(node *k, int d, G &g) {
        Value sm = P::e();
        auto add = [&](const Value &x) {
            return d ? P::op(x, sm) : P::op(sm, x);
        };
        int res = 0;
        while (k) {
            push(k);
            if (node *near = k->c[d]) {
                Value v = add(near->agg);
                if (!g(v)) {
                    k = near;
                    continue;
                }
                sm = v, res += near->sz;
            }
            Value v = add(k->v);
            if (!g(v)) break;
            sm = v, res++, k = k->c[d ^ 1];
        }
        return res;
    }
};

} // namespace algo::ds
