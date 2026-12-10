#include <bits/stdc++.h>

using namespace std;
namespace rgs = std::ranges;

#define PARENS ()

#define EXPAND(...) EXPAND4(EXPAND4(EXPAND4(EXPAND4(__VA_ARGS__))))
#define EXPAND4(...) EXPAND3(EXPAND3(EXPAND3(EXPAND3(__VA_ARGS__))))
#define EXPAND3(...) EXPAND2(EXPAND2(EXPAND2(EXPAND2(__VA_ARGS__))))
#define EXPAND2(...) EXPAND1(EXPAND1(EXPAND1(EXPAND1(__VA_ARGS__))))
#define EXPAND1(...) __VA_ARGS__

#define FOR_EACH(macro, ...)                                    \
    __VA_OPT__(EXPAND(FOR_EACH_HELPER(macro, __VA_ARGS__)))

#define FOR_EACH_HELPER(macro, a1, ...)                         \
    macro(a1)                                                   \
    __VA_OPT__(FOR_EACH_AGAIN PARENS (macro, __VA_ARGS__))

#define FOR_EACH_AGAIN() FOR_EACH_HELPER

#define DEBUG_PART(x) std::cout << " " #x ":" << (x);

#define DEBUG(...)                                              \
    do {                                                        \
        std::cout << "[DEBUG]:";                                \
        FOR_EACH(DEBUG_PART, __VA_ARGS__)                       \
        std::cout << std::endl;                                 \
    } while (0)

template <typename T>
std::string bin(T v) {
    return std::bitset<64>(static_cast<unsigned long long>(v)).to_string();
}

using ll = long long;
using ull = unsigned long long;
using vi = vector<int>;
using vll = vector<ll>;
using ld = long double;
using vld = vector<long double>;
using pii = pair<int, int>;

/* ------------------ overloads ------------------ */
template<class T>
std::ostream& operator<<(std::ostream& os, const std::vector<T>& v);
template<>
std::ostream& operator<<(std::ostream& os, const std::vector<char>& v);
template<class K, class Q>
std::ostream& operator<<(std::ostream& os, const std::pair<K, Q>& v);
template<class T>
vector<T> operator+(const vector<T>& a, const vector<T>& b);


/* ------------------ Memoize --------------------- */
// function_traits
template <typename T, typename = void>
struct function_traits;

// function pointer
template <typename R, typename... Args>
struct function_traits<R(*)(Args...), void> {
    using return_type = R;
    using args_tuple  = std::tuple<Args...>;
    static constexpr std::size_t arity = sizeof...(Args);
};

// function type (i.e. decltype(f) = R(Args...) )
template <typename R, typename... Args>
struct function_traits<R(Args...), void> {
    using return_type = R;
    using args_tuple  = std::tuple<Args...>;
    static constexpr std::size_t arity = sizeof...(Args);
};

// std::function
template <typename R, typename... Args>
struct function_traits<std::function<R(Args...)>, void> {
    using return_type = R;
    using args_tuple  = std::tuple<Args...>;
    static constexpr std::size_t arity = sizeof...(Args);
};

// member function（const / non-const）
template <typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...), void> {
    using return_type = R;
    using args_tuple  = std::tuple<Args...>;
    static constexpr std::size_t arity = sizeof...(Args);
};

template <typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...) const, void> {
    using return_type = R;
    using args_tuple  = std::tuple<Args...>;
    static constexpr std::size_t arity = sizeof...(Args);
};

// lambda / struct with operator()
template <typename F>
struct function_traits<F, std::void_t<decltype(&F::operator())>>
    : function_traits<decltype(&F::operator())> {};

// TupleHash
inline void hash_combine(std::size_t& seed, std::size_t v) {
    seed ^= v + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
}

inline std::size_t fmix64(std::size_t k) {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdULL;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ULL;
    k ^= k >> 33;
    return k;
}

template <typename Tuple, std::size_t... I>
std::size_t tuple_hash_impl(const Tuple& t, std::index_sequence<I...>) {
    std::size_t seed = 0;
    (hash_combine(seed,
        std::hash<std::tuple_element_t<I, Tuple>>{}(std::get<I>(t))), ...);
    return fmix64(seed);
}

struct TupleHash {
    template <typename... Ts>
    std::size_t operator()(const std::tuple<Ts...>& t) const {
        return tuple_hash_impl(t, std::index_sequence_for<Ts...>{});
    }
};

// Memoized Class
template <typename F>
class Memoized {
    using Traits    = function_traits<F>;
    using R         = std::decay_t<typename Traits::return_type>;
    using ArgsTuple = typename Traits::args_tuple;

    // make (i.e. const std::string&) decay to (std::string)
    template <typename T> struct decay_tuple;
    template <typename... Args>
    struct decay_tuple<std::tuple<Args...>> {
        using type = std::tuple<std::decay_t<Args>...>;
    };
    using KeyType = typename decay_tuple<ArgsTuple>::type;

    F func_;
    std::unordered_map<KeyType, R, TupleHash> cache_;

    template <std::size_t... I, typename... CallArgs>
    KeyType make_key(std::index_sequence<I...>, CallArgs&&... args) const {
        return KeyType{
            static_cast<std::decay_t<std::tuple_element_t<I, ArgsTuple>>>(
                std::forward<CallArgs>(args))...
        };
    }

public:
    explicit Memoized(F f) : func_(std::move(f)) {}

    template <typename... CallArgs>
    R operator()(CallArgs&&... args) {
        static_assert(sizeof...(CallArgs) == Traits::arity,
                      "Argument count mismatch");

        if constexpr (std::is_void_v<R>) {
            func_(std::forward<CallArgs>(args)...);
        } else {
            KeyType key = make_key(
                std::index_sequence_for<CallArgs...>{},
                std::forward<CallArgs>(args)...);

            if (auto it = cache_.find(key); it != cache_.end()) {
                return it->second;
            }

            R result = func_(std::forward<CallArgs>(args)...);
            auto [it, ok] = cache_.emplace(std::move(key), std::move(result));
            return it->second;
        }
    }

    void clear()             { cache_.clear(); }
    std::size_t size() const { return cache_.size(); }
    const std::unordered_map<KeyType, R, TupleHash>& get_cache() const {
        return cache_;
    }
};

template <typename F>
auto memoize(F f) {
    return Memoized<std::decay_t<F>>(std::move(f));
}

/* ---------------------- Macro & Alias & Utility ----------------------- */
#define YES cout << "YES\n"
#define NO cout << "NO\n"
constexpr int inf   = 1'000'000'000;
// constexpr ll  infLL = 0xffffffffLL;
constexpr ll  infLL = 1'000'000'000'000LL;
constexpr int NEG = -1'000'000'000;
constexpr int MOD = 998244353;
// constexpr int MOD = 676767677;

constexpr int N = 1000001;

template<typename T = int>
inline vector<T> range(T l, T r) {
    if (l >= r) return {};
    size_t len = r - l;
    vector<T> res(len);
    iota(res.begin(), res.end(), l);
    return res;
}

ull primehash(int p) {
    static vector<ull> h(N + 1, 0);
    static mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());
    if (h[p] == 0) {
        ull v = rng();
        while (v == 0) v = rng();
        v = fmix64(v);
        h[p] = v;
    }
    return h[p];
};

/* ---------------------- Data Structures -------------------- */
inline int bit_length(int x) {
    return x ? 32 - __builtin_clz((unsigned)x) : 0;
}
 
enum OpFlag : unsigned {
    OP_SUM = 1u << 0,
    OP_MIN = 1u << 1,
    OP_MAX = 1u << 2,
    OP_GCD = 1u << 3,
    OP_ALL = OP_SUM | OP_MIN | OP_MAX | OP_GCD,
};
 
struct Node {
    long long sum = 0;
    int mi = INT_MAX;
    int mx = INT_MIN;
    int g = 0;
};
 
template<unsigned OpMask>
inline Node make_node(int x) {
    Node r;
    if constexpr (OpMask & OP_SUM) r.sum = x;
    if constexpr (OpMask & OP_MIN) r.mi  = x;
    if constexpr (OpMask & OP_MAX) r.mx  = x;
    if constexpr (OpMask & OP_GCD) r.g   = std::abs(x);
    return r;
}
 
template<unsigned OpMask>
inline Node merge_node(const Node& a, const Node& b) {
    Node r;
    if constexpr (OpMask & OP_SUM) r.sum = a.sum + b.sum;
    if constexpr (OpMask & OP_MIN) r.mi  = std::min(a.mi, b.mi);
    if constexpr (OpMask & OP_MAX) r.mx  = std::max(a.mx, b.mx);
    if constexpr (OpMask & OP_GCD) r.g   = std::gcd(a.g, b.g);
    return r;
}
 
template<unsigned OpMask=OP_MAX>
class ST {
    static_assert(OpMask != 0, "OpMask must contain at least one OpFlag");
    static constexpr bool kIdem = !(OpMask & OP_SUM);
 
    int n = 0, w = 0;
    std::vector<std::vector<Node>> st;
 
public:
    explicit ST(const std::vector<int>& a)
        : n((int)a.size()), w(bit_length(n))
    {
        if (n == 0) return;
        st.assign(n, std::vector<Node>(w));
        for (int i = 0; i < n; ++i) {
            st[i][0] = make_node<OpMask>(a[i]);
        }
        for (int j = 1; j < w; ++j) {
            for (int i = 0; i + (1 << j) <= n; ++i) {
                st[i][j] = merge_node<OpMask>(st[i][j-1], st[i+(1<<(j-1))][j-1]);
            }
        }
    }
 
    template<unsigned QMask=OpMask>
    Node query(int l, int r) const {
        static_assert((QMask & ~OpMask) == 0,
                      "QMask must be a subset of OpMask");
        assert(0 <= l && l < r && r <= n);
        if constexpr ((QMask & OP_SUM) == 0) {
            int k = bit_length(r - l) - 1;
            return merge_node<QMask>(st[l][k], st[r - (1<<k)][k]);
        } else {
            Node res;
            bool first = true;
            for (int k = w - 1; k >= 0; --k) {
                if (l + (1 << k) <= r) {
                    if (first) {
                        res = st[l][k];
                        first = false;
                    } else {
                        res = merge_node<QMask>(res, st[l][k]);
                    }
                    l += 1 << k;
                }
            }
            return res;
        }
    }
};

class Fenwick {
    int n;
    std::vector<ll> tree;
public:
    Fenwick(int N) : n(N), tree(n+2, 0) {}

    void add(int i, ll x) {
        while (i <= n) {
            tree[i] = max(tree[i], x);
            i += i & -i;
        }
    }

    ll query(int i) {
        ll s = 0;
        while (i > 0) {
            s  = max(tree[i], s);
            i -= i & -i;
        }
        return s;
    }
};

class UF{
public:
    int n;
    vector<int> id;
    int N_components;
    vector<int> sz;
    ll t = 0LL;
    vector<char> active;

    UF(int N) : n(N), N_components(N){
        id.resize(N);
        // active = vector<char>(N, false);
        sz = vector<int>(N,1);
        for (int i = 0; i < N; i++){
            id[i] = i;
        }
    };

    ll cnt(int g) {
        return 1LL * sz[g] * (sz[g] + 1) / 2;
    }

    void insert_union(int p, int q){
        int pRoot = find(p);
        int qRoot = find(q);
        if (pRoot == qRoot) return;
        
        // t -= cnt(pRoot) + cnt(qRoot);
        if (sz[pRoot] < sz[qRoot]) {
            id[pRoot] = qRoot;
            sz[qRoot] += sz[pRoot];
            // t += cnt(qRoot);
        } else {
            id[qRoot] = pRoot; 
            sz[pRoot] += sz[qRoot];
            // t += cnt(pRoot);
        }

        --N_components;
    };

    void activate(int i) {
        active[i] = true;
        t += 1;

        if (i > 0 && active[i - 1]) {
            insert_union(i, i - 1);
        }
        if (i < n && active[i + 1]) {
            insert_union(i, i + 1);
        }
    }

    int find(int p){
        while(p != id[p]) p = id[p];
        return p;
    };

    bool connected(int p, int q){ return find(p) == find(q);};
    
    int count(){
        return N_components;
    };

    void print(){
        for (int i = 0; i < n; i++){
            cout << i << "->" << id[i] << endl;
        }
    };
};	

long long qpow(long long a, int n) {
    long long res = 1LL;
    while (n) {
        if (n & 1) {
            res = res * a % MOD;
        }
        a = a * a % MOD;
        n >>= 1;
    }
    return res % MOD;
}

/* ---------------------- Solution -------------------- */
void preprocess() {

}

void solve() {
    int n, k;
    cin >> n >> k;
    vi a(n);
    for (int& x: a) cin >> x;
    rgs::sort(a);
    int mex = 0, j = -1;
    for (int i = 0; i < n; ++i) {
        if (mex == a[i]) {
            ++mex;
        }
        if (j == -1 && i < n-1 && a[i] == a[i+1]) {
            j = i;
        }
    }

    if (j == -1) {
        if (mex >= n-1) {
            cout << 1LL * n * (n-1) / 2 << endl; 
        } else {
            cout << 1LL * mex * (mex-1) / 2 + 
                (k & 1 ? 1LL * mex * (n-mex) : 1LL * (mex+1) * (n-mex)) << endl; 
        }
    } else {
        int x = a[j];
        if (x > mex) {
            cout << 1LL * mex * (mex-1) / 2 + 
                (k & 1 ? 1LL * mex * (n-mex) : 1LL * (mex+1) * (n-mex)) << endl; 
        } else {
            if (k == 1) {
                ll ans = 0;
                for (int i = 0; i < n; ) {
                    int y = a[i], c = 0;
                    while (i < n && a[i] == y) {
                        ++c;
                        ++i;
                    }
                    if (c > 1 || y > mex) ans += 1LL * c * mex;
                    else ans += y;
                }
                cout << ans << endl;
            } else 
                cout << 1LL * x * (x-1) / 2 + 
                    (k & 1 ? 1LL * (x+1) * (n-x) : 1LL * x * (n-x)) << endl; 
        }
    }
}

int main() {
#ifdef LOCAL
    freopen("input.txt", "r", stdin);
    // freopen("output.txt", "w", stdout);
#endif
    preprocess();
    ios::sync_with_stdio(false);
    cin.tie(0);
    
#ifdef LOCAL
    auto start = std::chrono::steady_clock::now();
#endif
    int t = 1;
    cin >> t;
    while (t--) solve();
#ifdef LOCAL
    auto end = std::chrono::steady_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    DEBUG(time);
#endif
}

template<class T>
std::ostream& operator<<(std::ostream& os, const std::vector<T>& v) {
    for (int i = 0; i < v.size(); ++i) {
        os << (i > 0 ? " " : "") << v[i];
    }
    return os;
}

template<>
std::ostream& operator<<(std::ostream& os, const std::vector<char>& v) {
    for (int i = 0; i < v.size(); ++i) {
        os << v[i];
    }
    return os;
}

template<class T>
vector<T> operator+(const vector<T>& a, const vector<T>& b) {
    if (a.size() != b.size()) return {};
    vector<T> res(a.size());
    for (int i = 0; i < a.size(); ++i) {
        res[i] = a[i] + b[i];
    }
    return res;
}

template<class K, class Q>
std::ostream& operator<<(std::ostream& os, const std::pair<K, Q>& v) {
    os << "(" << v.first << ", " << v.second << ")";
    return os;
}