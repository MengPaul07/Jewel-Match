#pragma once

// 固定容量的顺序栈，用于保存撤销快照。
template <typename T, int Capacity>
class Stack
{
    static_assert(Capacity > 0, "Stack capacity must be positive");

public:
    bool push(const T &value)
    {
        if (full())
            return false;

        elements_[size_] = value;
        ++size_;
        return true;
    }

    bool pop(T &out)
    {
        if (empty())
            return false;

        out = elements_[size_ - 1];
        --size_;
        return true;
    }

    bool top(T &out) const
    {
        if (empty())
            return false;

        out = elements_[size_ - 1];
        return true;
    }

    bool empty() const { return size_ == 0; }
    bool full() const { return size_ == Capacity; }
    int size() const { return size_; }
    void clear() { size_ = 0; }

private:
    T elements_[Capacity]{};
    int size_ = 0;
};
