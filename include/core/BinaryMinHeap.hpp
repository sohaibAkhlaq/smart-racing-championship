#pragma once

#include <vector>
#include <functional>
#include <stdexcept>
#include <utility>

namespace src {

template <typename T, typename Compare = std::less<T>>
class BinaryMinHeap {
public:
    explicit BinaryMinHeap(Compare comp = Compare()) : comp_(comp) {}

    void push(const T& value) {
        heap_.push_back(value);
        siftUp(heap_.size() - 1);
        insertions_++;
    }

    void push(T&& value) {
        heap_.push_back(std::move(value));
        siftUp(heap_.size() - 1);
        insertions_++;
    }

    T pop() {
        if (heap_.empty()) {
            throw std::runtime_error("Cannot pop from empty heap");
        }
        T root = std::move(heap_[0]);
        heap_[0] = std::move(heap_.back());
        heap_.pop_back();
        if (!heap_.empty()) {
            siftDown(0);
        }
        extractions_++;
        return root;
    }

    const T& top() const {
        if (heap_.empty()) {
            throw std::runtime_error("Cannot peek empty heap");
        }
        peeks_++;
        return heap_[0];
    }

    size_t size() const { return heap_.size(); }
    bool empty() const { return heap_.empty(); }

    void clear() {
        heap_.clear();
    }

    // Instrumentation counters
    long long getOperations() const {
        return insertions_ + extractions_ + peeks_ + comparisons_;
    }
    long long getInsertions() const { return insertions_; }
    long long getExtractions() const { return extractions_; }
    long long getPeeks() const { return peeks_; }
    long long getComparisons() const { return comparisons_; }

    void resetStats() {
        insertions_ = 0;
        extractions_ = 0;
        peeks_ = 0;
        comparisons_ = 0;
    }

    // Direct access for inspection / heapify
    const std::vector<T>& data() const { return heap_; }

private:
    std::vector<T> heap_;
    Compare comp_;
    mutable long long insertions_{0};
    mutable long long extractions_{0};
    mutable long long peeks_{0};
    mutable long long comparisons_{0};

    void siftUp(size_t index) {
        while (index > 0) {
            size_t parent = (index - 1) / 2;
            comparisons_++;
            if (comp_(heap_[index], heap_[parent])) {
                std::swap(heap_[index], heap_[parent]);
                index = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(size_t index) {
        size_t n = heap_.size();
        while (true) {
            size_t left = 2 * index + 1;
            size_t right = 2 * index + 2;
            size_t smallest = index;

            if (left < n) {
                comparisons_++;
                if (comp_(heap_[left], heap_[smallest])) {
                    smallest = left;
                }
            }
            if (right < n) {
                comparisons_++;
                if (comp_(heap_[right], heap_[smallest])) {
                    smallest = right;
                }
            }

            if (smallest != index) {
                std::swap(heap_[index], heap_[smallest]);
                index = smallest;
            } else {
                break;
            }
        }
    }
};

} // namespace src
