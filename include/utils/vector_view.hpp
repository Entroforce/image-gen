#pragma once

#include <vector>

template <typename T>
class VectorView {
public:
    VectorView(const std::vector<T>& vec, std::size_t begin, std::size_t end) : vec_(vec), begin_(begin), end_(end) {}

    const T& operator[](std::size_t i) const {
        return vec_[i];
    }

    std::size_t size() const { return end_ - begin_; }

    auto first() const { return begin_; }
    auto last() const { return end_; }

    auto begin() const { return vec_.begin() + begin_; }
    auto end() const { return vec_.begin() + end_; }

private:
    const std::vector<T>& vec_;
    std::size_t begin_;
    std::size_t end_;
};
