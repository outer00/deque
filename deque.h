#include <array>
#include <iostream>
#include <iterator>
#include <type_traits>
#include <vector>

template <typename T>
class Deque {
 public:
  struct Flat;

 private:
  size_t flats_begin_;
  size_t flats_end_;
  size_t size_;
  size_t cap_;
  Flat** flats_;
  static const size_t FlatSz = 32;

 public:
  struct Flat {
    T* data;
    size_t end;
    size_t begin;

    Flat() : end(0), begin(0) {
      data = reinterpret_cast<T*>(new char[FlatSz * sizeof(T)]);
    }

    ~Flat() {
      for (size_t i = begin; i < end; ++i) {
        (data + i)->~T();
      }
      delete[] reinterpret_cast<char*>(data);
    }

    void push_front(const T& val) {
      try {
        size_t new_beg = end == 0 ? FlatSz - 1 : begin - 1;
        size_t new_end = end == 0 ? FlatSz : end;
        new (data + new_beg) T(val);
        begin = new_beg;
        end = new_end;
      } catch (...) {
        throw;
      }
    }

    void pop_front() {
      (data + begin)->~T();
      ++begin;
    }

    void push_back(const T& val) {
      new (data + end) T(val);
      ++end;
    }

    void pop_back() {
      (data + end - 1)->~T();
      if (end) {
        --end;
      }
    }

    const T& at(size_t ps) const {
      if (ps < begin || ps >= end) {
        throw std::out_of_range("error");
      }
      return data[ps];
    }

    T& at(size_t ps) {
      if (ps < begin || ps >= end) {
        throw std::out_of_range("error");
      }
      return data[ps];
    }

    T& operator[](size_t ps) { return data[ps]; }

    const T& operator[](size_t ps) const { return data[ps]; }
  };  // ok

  template <bool is_const>
  struct iter {

    using flat_ptr = Flat**;
    using pointer = std::conditional_t<is_const, const T*, T*>;
    using reference = std::conditional_t<is_const, T const&, T&>;
    using value_type = T;
    friend Deque;
    pointer ptr_;
    size_t pos_;
    flat_ptr flat_;

    iter& operator=(const iter& oth) = default;

    iter(const iter& oth) = default;

    iter() = default;

    pointer operator->() const { return ptr_; }

    reference operator*() const { return *ptr_; }

    reference operator[](ptrdiff_t delt) const {
      ptrdiff_t ptrd = (ptr_ - (*flat_)->data);
      return (flat_ + count(ptrd, delt))->data +
             (ptrd + delt + FlatSz) % FlatSz;
    }

    iter& operator+=(ptrdiff_t delt) {
      ptrdiff_t ptrd = (ptr_ - (*flat_)->data);
      flat_ += count(ptrd, delt);
      ptr_ = (*flat_)->data + (ptrd + delt + FlatSz) % FlatSz;
      pos_ += delt;
      return *this;
    }

    ptrdiff_t operator-(const iter& oth) const { return pos_ - oth.pos_; }

    bool operator==(const iter& oth) const {
      return ptr_ == oth.ptr_ && flat_ == oth.flat_;
    }

    iter operator--(int) {
      auto copy = *this;
      operator-=(1);
      return copy;
    }

    iter operator++(int) {
      auto copy = *this;
      operator+=(1);
      return copy;
    }

    iter& operator--() { return operator-=(1); }

    iter& operator++() { return operator+=(1); }

    iter& operator-=(ptrdiff_t delt) { return operator+=(-1 * delt); }

    operator iter<true>() const { return iter<true>(flat_, ptr_, pos_); }

    bool operator<(const iter& oth) const {
      return flat_ < oth.flat_ || (flat_ == oth.flat_ && ptr_ < oth.ptr_);
    }

    bool operator>=(const iter& oth) const { return !(*this < oth); }

    bool operator>(const iter& oth) const { return oth < *this; }

    bool operator<=(const iter& oth) const { return !(*this > oth); }

    friend iter operator+(ptrdiff_t ptrd, iter it) { return it += ptrd; }

    bool operator!=(const iter& оth) const { return !(*this == оth); }

    iter operator-(ptrdiff_t ptrd) const {
      auto copy = *this;
      return copy -= ptrd;
    }

    friend iter operator+(iter it, ptrdiff_t ptrd) { return it += ptrd; }

    explicit iter(flat_ptr flat, pointer ptr, size_t pos)
        : ptr_(ptr), pos_(pos), flat_(flat) {}

    ptrdiff_t count(ptrdiff_t ptrd, ptrdiff_t delt) {
      return ptrd + delt >= 0
                 ? (ptrd + delt) / static_cast<ptrdiff_t>(FlatSz)
                 : (ptrd + delt + 1 - static_cast<ptrdiff_t>(FlatSz)) /
                       static_cast<ptrdiff_t>(FlatSz);
    }
  };

  using iterator = iter<false>;
  using const_iterator = iter<true>;
  using reverse_iterator = std::reverse_iterator<iter<false>>;
  using const_reverse_iterator = std::reverse_iterator<iter<true>>;

  Deque() : flats_begin_(1), flats_end_(2), size_(0), cap_(2) {
    flats_ = new Flat*[2];
    flats_[0] = new Flat();
    flats_[1] = new Flat();
  }

  void null() {
    for (size_t i = 0; i < cap_; ++i) {
      flats_[i] = nullptr;
    }
  }

  Deque(size_t sz)
      : flats_begin_(0),
        flats_end_((sz + FlatSz) / FlatSz),
        size_(sz),
        cap_(flats_end_ + 1),
        flats_(new Flat*[cap_]) {
    null();
    size_t i = flats_begin_;
    try {
      for (; i <= flats_end_; ++i) {
        flats_[i] = new Flat();
        if (i < flats_end_ - 1) {
          flats_[i]->end = FlatSz;
        } else if (i == flats_end_ - 1) {
          flats_[i]->end = sz;
        } else {
          flats_[i]->end = 0;
        }
        if constexpr (std::is_default_constructible_v<T>) {
          size_t j = 0;
          sz -= FlatSz;
          try {
            for (; j < flats_[i]->end; ++j) {
              new (flats_[i]->data + j) T();
            }
          } catch (...) {
            size_t k = 0;
            for (; k < j; ++k) {
              (flats_[i]->data + k)->~T();
            }
            flats_[i]->end = 0;
            delete flats_[i];
            flats_[i] = nullptr;
            throw;
          }
        }
      }
    } catch (...) {
      this->~Deque();
      throw;
    }
  }

  Deque(size_t sz, const T& val)
      : flats_begin_(0),
        flats_end_((sz + FlatSz) / FlatSz),
        size_(sz),
        cap_(flats_end_ + 1),
        flats_(new Flat*[cap_]) {
    null();
    try {
      size_t cnt = 0;
      for (size_t i = 0; i <= flats_end_; ++i) {
        flats_[i] = new Flat();
        for (size_t state = cnt; cnt < std::min(size_, FlatSz + state); ++cnt) {
          flats_[i]->push_back(val);
        }
      }
    } catch (...) {
      this->~Deque();
      throw;
    }
  }

  Deque(const Deque<T>& oth)
      : flats_begin_(oth.flats_begin_),
        flats_end_(oth.flats_end_),
        size_(oth.size_),
        cap_(oth.cap_),
        flats_(new Flat*[oth.cap_]) {
    null();
    try {
      for (size_t i = flats_begin_; i < flats_end_; ++i) {
        flats_[i] = new Flat();
        for (size_t j = 0; j < oth.flats_[i]->end; ++j) {
          flats_[i]->push_back(oth.flats_[i]->at(j));
        }
      }
    } catch (...) {
      this->~Deque();
      throw;
    }
  }

  Deque<T>& operator=(Deque<T> oth) {
    Swap(oth);
    return *this;
  }

  size_t size() const noexcept { return size_; }

  ~Deque() {
    for (size_t i = 0; i < cap_; ++i) {
      if (flats_[i] != nullptr) {
        delete flats_[i];
      }
    }
    delete[] flats_;
  }

  const T& operator[](size_t val) const {
    size_t ps = val + flats_[flats_begin_]->begin;
    return flats_[flats_begin_ + ps / FlatSz]->data[ps % FlatSz];
  }

  T& operator[](size_t val) {
    size_t ps = val + flats_[flats_begin_]->begin;
    return flats_[flats_begin_ + ps / FlatSz]->data[ps % FlatSz];
  }

  const T& at(size_t val) const {
    if (val >= size_) {
      throw std::out_of_range("error");
    }
    size_t ps = val + flats_[flats_begin_]->begin;
    return flats_[flats_begin_ + ps / FlatSz]->at(ps % FlatSz);
  }

  T& at(size_t val) {
    if (val >= size_) {
      throw std::out_of_range("error");
    }
    size_t ps = val + flats_[flats_begin_]->begin;
    return flats_[flats_begin_ + ps / FlatSz]->at(ps % FlatSz);
  }

  const_iterator begin() const noexcept {
    return const_iterator(
        &flats_[flats_begin_],
        &flats_[flats_begin_]->data[flats_[flats_begin_]->begin], 0);
  }

  iterator begin() noexcept {
    return iterator(&flats_[flats_begin_],
                    &flats_[flats_begin_]->data[flats_[flats_begin_]->begin],
                    0);
  }

  std::reverse_iterator<iterator> rbegin() noexcept {
    return std::reverse_iterator(end());
  }

  std::reverse_iterator<const_iterator> rbegin() const noexcept {
    return std::reverse_iterator(cend());
  }

  const_iterator cbegin() const noexcept {
    return iterator(&flats_[flats_begin_],
                    &flats_[flats_begin_]->data[flats_[flats_begin_]->begin],
                    0);
  }

  std::reverse_iterator<const_iterator> crbegin() const noexcept {
    return std::reverse_iterator(cend());
  }

  const_iterator end() const noexcept {
    return iterator(&flats_[flats_end_ - 1],
                    &flats_[flats_end_ - 1]->data[flats_[flats_end_ - 1]->end],
                    size_);
  }

  iterator end() noexcept {
    return iterator(&flats_[flats_end_ - 1],
                    &flats_[flats_end_ - 1]->data[flats_[flats_end_ - 1]->end],
                    size_);
  }

  std::reverse_iterator<const_iterator> rend() const noexcept {
    return std::reverse_iterator(cbegin());
  }

  std::reverse_iterator<iterator> rend() noexcept {
    return std::reverse_iterator(begin());
  }

  const_iterator cend() const noexcept {
    return iterator(&flats_[flats_end_ - 1],
                    &flats_[flats_end_ - 1]->data[flats_[flats_end_ - 1]->end],
                    size_);
  }

  std::reverse_iterator<const_iterator> crend() const noexcept {
    return std::reverse_iterator(cbegin());
  }

  auto insert(iterator it, const T& value) {
    push_back(value);
    for (size_t i = size_ - 1; i > it.pos_; --i) {
      operator[](i) = operator[](i - 1);
    }
    operator[](it.pos_) = value;
    it = it.pos_ + begin();
    return it;
  }

  void erase(iterator it) {
    for (size_t i = it.pos_; i < size_ - 1; ++i) {
      operator[](i) = operator[](i + 1);
    }
    pop_back();
  }

  void push_back(const T& val) {
    flats_[flats_end_ - 1]->push_back(val);
    size_++;
    if (flats_[flats_end_ - 1]->end == FlatSz) {
      if (flats_end_ != cap_) {
        if (flats_[flats_end_] == nullptr) {
          flats_[flats_end_] = new Flat();
        }
        flats_end_++;
      } else {
        resize(cap_ * 3);
      }
    }
  }

  void pop_back() {
    if (flats_[flats_end_ - 1]->end == 0) {
      --flats_end_;
      delete flats_[flats_end_];
      flats_[flats_end_] = nullptr;
    }
    size_--;
    flats_[flats_end_ - 1]->pop_back();
  }

  void pop_front() {
    flats_[flats_begin_]->pop_front();
    size_--;
    if (flats_[flats_begin_]->begin == FlatSz) {
      delete flats_[flats_begin_];
      flats_[flats_begin_] = nullptr;
      if (flats_begin_ == flats_end_ - 1) {
        flats_[flats_begin_] = new Flat();
      } else {
        ++flats_begin_;
      }
    }
  }

  void push_front(const T& val) {
    if (flats_[flats_begin_]->begin == 0) {
      if (flats_begin_ == 0) {
        resize(cap_ * 3);
      }
      --flats_begin_;
      if (flats_[flats_begin_] == nullptr) {
        flats_[flats_begin_] = new Flat();
      }
    }
    flats_[flats_begin_]->push_front(val);
    ++size_;
  }

  void Swap(Deque<T>& oth) {
    std::swap(cap_, oth.cap_);
    std::swap(size_, oth.size_);
    std::swap(flats_end_, oth.flats_end_);
    std::swap(flats_, oth.flats_);
    std::swap(flats_begin_, oth.flats_begin_);
  }

  void resize(size_t cap) {
    try {
      size_t flat_cnt = flats_end_ - flats_begin_;
      size_t new_flats_end = (cap + flat_cnt) / 2;
      size_t new_flats_begin = (cap - flat_cnt) / 2;
      Flat** new_flats = new Flat*[cap];
      for (size_t i = 0; i < cap; ++i) {
        new_flats[i] = nullptr;
      }
      size_t new_flat_cnt = new_flats_end - new_flats_begin;
      new_flat_cnt != flat_cnt ? ++new_flats_end : new_flats_end;
      size_t j = new_flats_begin;
      for (size_t i = flats_begin_; i <= std::min(flats_end_, cap_ - 1); ++i) {
        new_flats[j] = std::move(flats_[i]);
        flats_[i] = nullptr;
        ++j;
      }
      if (new_flats[new_flats_end - 1]->end == FlatSz) {
        new_flats[new_flats_end++] = new Flat();
      }
      delete[] flats_;
      cap_ = cap;
      flats_begin_ = new_flats_begin;
      flats_end_ = new_flats_end;
      flats_ = new_flats;
    } catch (...) {
      throw;
    }
  }
};