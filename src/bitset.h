#pragma once
#include <cstdint>
#include <stdexcept>

// 每个 64 位字保存 64 格，棋盘坐标按行展开。
template<int N>
class BitSet {
    static_assert(N > 0);
    using Word = std::uint64_t;
    Word words_[(N+63)/64]{};
    static Word mask(int i) {
        if (i < 0 || i >= N) throw std::out_of_range("BitSet index");
        return Word{1} << (i % 64);
    }
public:
    BitSet() = default;
    explicit BitSet(Word bits) {
        if constexpr (N < 64) bits &= (Word{1} << N) - 1;
        words_[0] = bits;
    }
    void set(int i) { const auto m = mask(i); words_[i/64] |= m; }
    void reset(int i) { const auto m = mask(i); words_[i/64] &= ~m; }
    void reset() { for (auto &w : words_) w = 0; }
    bool test(int i) const { const auto m = mask(i); return (words_[i/64] & m) != 0; }
    bool operator[](int i) const { return test(i); }
    bool any() const { for (auto w : words_) if (w) return true; return false; }
    bool none() const { return !any(); }
    int count() const {
        int total = 0;
        for (auto w : words_)
            while (w) {
                w &= w - 1; // 每次去掉最低位的 1
                ++total;
            }
        return total;
    }
    bool operator==(const BitSet &other) const {
        for (int i=0; i<(N+63)/64; ++i)
            if (words_[i] != other.words_[i]) return false;
        return true;
    }
};
