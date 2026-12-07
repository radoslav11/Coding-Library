#ifndef RADIX_SORT_HPP
#define RADIX_SORT_HPP

#include <bits/stdc++.h>
using namespace std;

// Stable LSD radix sort in O(n * ceil(bits / B)) time and O(n) extra memory.
// radix_sort(v) sorts a vector of any integer type T (signed too, the sign
// bit is flipped, so there is no assumption on the values).
// radix_sort_by(v, key) sorts any vector by an unsigned integer key(x). Two
// examples, a pair by its first and a vector of indices by another array:
//   radix_sort_by(v, [](auto& p) { return (uint32_t)p.first; });
//   radix_sort_by(idx, [&](int i) { return (uint64_t)val[i]; });
// key is called a few times per element, so it should be cheap.
// Speed tricks:
// - Only the range hi - lo of the keys matters. It gives the number of bits,
//   so small values (also negative ones, or 64-bit ones) need few passes.
// - The bits are split into equal digits of at most 11 bits (8 for tiny n,
//   so the counters fit in L1), e.g. 31 bits are 3 passes of 11, 16 bits are
//   2 passes of 8. Bigger digits (16) were only 10-15% faster for n = 1e7
//   and 2x slower for n <= 1e5.
// - All histograms are built in one read pass, and a pass whose digit is the
//   same for every element is skipped.
// - The two buffers are swapped after every pass, so there is no copying.
// - For n < SMALL it is just stable_sort, as the counters cost more there.

template<class T, class F>
void radix_sort_by(vector<T>& v, F key) {
    using K = decay_t<decltype(key(v[0]))>;
    const int MIN_B = 8, MAX_B = 11, SMALL = 64;

    int n = (int)v.size();
    if(n < SMALL) {
        stable_sort(v.begin(), v.end(), [&](const T& a, const T& b) {
            return key(a) < key(b);
        });
        return;
    }

    K lo = key(v[0]), hi = lo;
    for(const T& x: v) {
        K k = key(x);
        lo = min(lo, k);
        hi = max(hi, k);
    }

    if(lo == hi) {
        return;
    }

    int bits = 64 - __builtin_clzll((uint64_t)(hi - lo));
    int max_b = min(MAX_B, max(MIN_B, 32 - __builtin_clz(n)));
    int passes = (bits + max_b - 1) / max_b;
    int B = (bits + passes - 1) / passes, MASK = (1 << B) - 1;

    vector<int> cnt(passes << B, 0);
    for(const T& x: v) {
        K k = key(x) - lo;
        for(int p = 0; p < passes; p++) {
            cnt[(p << B) + ((k >> (p * B)) & MASK)]++;
        }
    }

    K first = key(v[0]) - lo;
    vector<T> tmp(n);
    for(int p = 0; p < passes; p++) {
        int shift = p * B;
        int* pos = cnt.data() + (p << B);
        if(pos[(first >> shift) & MASK] == n) {
            continue;
        }

        int sum = 0;
        for(int i = 0; i <= MASK; i++) {
            int c = pos[i];
            pos[i] = sum;
            sum += c;
        }

        for(const T& x: v) {
            tmp[pos[((key(x) - lo) >> shift) & MASK]++] = x;
        }

        v.swap(tmp);
    }
}

template<class T>
void radix_sort(vector<T>& v) {
    using U = make_unsigned_t<T>;
    const U flip = is_signed_v<T> ? U(U(1) << (sizeof(T) * 8 - 1)) : U(0);
    radix_sort_by(v, [&](T x) { return U(U(x) ^ flip); });
}

#endif  // RADIX_SORT_HPP
