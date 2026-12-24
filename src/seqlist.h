#pragma once
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>
#include <climits>

// 连续存储。T 需要可默认构造、可赋值。只有前 length_ 项属于逻辑序列。
template<class T>
class SeqList {
    std::unique_ptr<T[]> data_;
    int length_ = 0;
    int capacity_ = 0;

    void check(int i) const {
        if (i < 0 || i >= length_) throw std::out_of_range("SeqList index");
    }
public:
    SeqList() = default;
    SeqList(std::initializer_list<T> values) {
        reserve(int(values.size()));
        for (const auto &v : values) append(v);
    }
    SeqList(const SeqList &other) {
        reserve(other.length_);
        for (const auto &v : other) append(v);
    }
    SeqList(SeqList &&other) noexcept { swap(other); }
    SeqList &operator=(SeqList other) noexcept {
        swap(other);
        return *this;
    }
    void swap(SeqList &other) noexcept {
        data_.swap(other.data_);
        std::swap(length_, other.length_);
        std::swap(capacity_, other.capacity_);
    }
    int size() const { return length_; }
    int capacity() const { return capacity_; }
    bool isEmpty() const { return length_ == 0; }
    const T *begin() const { return data_.get(); }
    const T *end() const { return length_ ? begin() + length_ : begin(); }
    T &operator[](int i) { check(i); return data_[i]; }
    const T &operator[](int i) const { check(i); return data_[i]; }
    const T &first() const { return (*this)[0]; }
    const T &last() const { return (*this)[length_-1]; }
    int indexOf(const T &value) const {
        for (int i=0; i<length_; ++i)
            if (data_[i] == value) return i;
        return -1;
    }
    void reserve(int n) {
        if (n < 0) throw std::length_error("SeqList capacity");
        if (n <= capacity_) return;
        auto next = std::make_unique<T[]>(n);
        for (int i=0; i<length_; ++i)
            next[i] = std::move_if_noexcept(data_[i]);
        data_.swap(next);
        capacity_ = n;
    }
    // 先按值接收，扩容时也允许追加本表已有元素。
    void insert(int pos, T value) {
        if (pos < 0 || pos > length_) throw std::out_of_range("SeqList insert");
        if (length_ == capacity_) {
            if (capacity_ > INT_MAX / 2) throw std::length_error("SeqList full");
            reserve(capacity_ ? 2 * capacity_ : 4);
        }
        for (int i=length_; i>pos; --i)
            data_[i] = std::move(data_[i-1]);
        data_[pos] = std::move(value);
        ++length_;
    }
    void append(T value) { insert(length_, std::move(value)); }
    void removeAt(int pos) {
        check(pos);
        for (int i=pos; i+1<length_; ++i)
            data_[i] = std::move(data_[i+1]);
        data_[--length_] = T{};
    }
    void resize(int n) {
        reserve(n);
        while (length_ > n) removeAt(length_-1);
        length_ = n;
    }
    void clear() { resize(0); }
    void swapItemsAt(int a,int b) { std::swap((*this)[a],(*this)[b]); }
    bool operator==(const SeqList &other) const {
        if (length_ != other.length_) return false;
        for (int i=0; i<length_; ++i)
            if (!(data_[i] == other.data_[i])) return false;
        return true;
    }
    bool operator!=(const SeqList &other) const { return !(*this == other); }
};
