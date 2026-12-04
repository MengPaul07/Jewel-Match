#pragma once

// 固定容量的循环队列。head_ 指向队首，tail_ 指向下一个写入位置。
template <typename T, int Capacity>
class Queue
{
    static_assert(Capacity > 0, "Queue capacity must be positive");

public:
    bool enqueue(const T &value)
    {
        if (full())
            return false;

        elements_[tail_] = value;
        tail_ = (tail_ + 1) % Capacity;
        ++size_;
        return true;
    }

    bool dequeue(T &out)
    {
        if (empty())
            return false;

        out = elements_[head_];
        head_ = (head_ + 1) % Capacity;
        --size_;
        return true;
    }

    bool front(T &out) const
    {
        if (empty())
            return false;

        out = elements_[head_];
        return true;
    }

    bool empty() const { return size_ == 0; }
    bool full() const { return size_ == Capacity; }
    int size() const { return size_; }

    void clear()
    {
        head_ = 0;
        tail_ = 0;
        size_ = 0;
    }

private:
    T elements_[Capacity]{};
    int head_ = 0;
    int tail_ = 0;
    int size_ = 0;
};
