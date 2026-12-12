#ifndef ARRAY_H
#define ARRAY_H

#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <stdexcept>
#include <utility>

template <typename T>
class Array final {
public:
    class Iterator {
    public:
        const T& get() const {
            assert(index_ >= 0 && index_ < array_->size_);
            return array_->data_[index_];
        }

        void set(const T& value) {
            assert(index_ >= 0 && index_ < array_->size_);
            array_->data_[index_] = value;
        }

        void next() { index_ += step_; }

        bool hasNext() const {
            return index_ >= 0 && index_ < array_->size_;
        }

    private:
        friend class Array;

        Iterator(Array* array, int index, int step)
            : array_(array), index_(index), step_(step) {}

        Array* array_;
        int index_;
        int step_;
    };

    class ConstIterator {
    public:
        const T& get() const {
            assert(index_ >= 0 && index_ < array_->size_);
            return array_->data_[index_];
        }

        void next() { index_ += step_; }

        bool hasNext() const {
            return index_ >= 0 && index_ < array_->size_;
        }

    private:
        friend class Array;

        ConstIterator(const Array* array, int index, int step)
            : array_(array), index_(index), step_(step) {}

        const Array* array_;
        int index_;
        int step_;
    };

    Array() : Array(kDefaultCapacity) {}

    explicit Array(int capacity) : data_(nullptr), size_(0), capacity_(0) {
        assert(capacity >= 0);
        if (capacity == 0) {
            return;
        }
        data_ = static_cast<T*>(
            std::malloc(sizeof(T) * static_cast<std::size_t>(capacity)));
        if (data_ == nullptr) {
            throw std::bad_alloc();
        }
        capacity_ = capacity;
    }

    Array(const Array& other) : data_(nullptr), size_(0), capacity_(0) {
        if (other.capacity_ == 0) {
            return;
        }
        data_ = static_cast<T*>(
            std::malloc(sizeof(T) * static_cast<std::size_t>(other.capacity_)));
        if (data_ == nullptr) {
            throw std::bad_alloc();
        }
        capacity_ = other.capacity_;
        try {
            for (; size_ < other.size_; ++size_) {
                new (data_ + size_) T(other.data_[size_]);
            }
        } catch (...) {
            for (int i = 0; i < size_; ++i) {
                data_[i].~T();
            }
            std::free(data_);
            data_ = nullptr;
            size_ = 0;
            capacity_ = 0;
            throw;
        }
    }

    Array(Array&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    Array& operator=(Array other) {
        swap(other);
        return *this;
    }

    ~Array() {
        for (int i = 0; i < size_; ++i) {
            data_[i].~T();
        }
        std::free(data_);
    }

    int insert(const T& value) { return insert(size_, value); }

    int insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);
        T stored(value);
        if (size_ == capacity_) {
            const int next_capacity = capacity_ == 0 ? 1 : capacity_ * 2;
            reallocate(next_capacity);
        }
        for (int i = size_; i > index; --i) {
            new (data_ + i) T(std::move_if_noexcept(data_[i - 1]));
            data_[i - 1].~T();
        }
        new (data_ + index) T(std::move_if_noexcept(stored));
        ++size_;
        return index;
    }

    void remove(int index) {
        assert(index >= 0 && index < size_);
        data_[index].~T();
        for (int i = index; i < size_ - 1; ++i) {
            new (data_ + i) T(std::move_if_noexcept(data_[i + 1]));
            data_[i + 1].~T();
        }
        --size_;
    }

    T& operator[](int index) {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    const T& operator[](int index) const {
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    int size() const { return size_; }

    Iterator iterator() { return Iterator(this, 0, 1); }

    ConstIterator iterator() const { return ConstIterator(this, 0, 1); }

    Iterator reverseIterator() { return Iterator(this, size_ - 1, -1); }

    ConstIterator reverseIterator() const {
        return ConstIterator(this, size_ - 1, -1);
    }

private:
    static constexpr int kDefaultCapacity = 8;

    T* data_;
    int size_;
    int capacity_;

    void reallocate(int new_capacity) {
        T* fresh = static_cast<T*>(
            std::malloc(sizeof(T) * static_cast<std::size_t>(new_capacity)));
        if (fresh == nullptr) {
            throw std::bad_alloc();
        }

        int constructed = 0;
        try {
            for (; constructed < size_; ++constructed) {
                new (fresh + constructed) T(std::move_if_noexcept(data_[constructed]));
            }
        } catch (...) {
            for (int i = 0; i < constructed; ++i) {
                fresh[i].~T();
            }
            std::free(fresh);
            throw;
        }

        for (int i = 0; i < size_; ++i) {
            data_[i].~T();
        }
        std::free(data_);
        data_ = fresh;
        capacity_ = new_capacity;
    }

    void swap(Array& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }
};

#endif
