#pragma once

#include "core.hpp"
#include "util/optional.hpp"

#include <cstring>

namespace kawa {
template<typename T>
class SparseSet {
public:
  SparseSet(size_t max_size) : _dense(), _sparse(make_unique_array<u32>(uninitialized, max_size)) {
    memset(_sparse.data(), 0xFF, _sparse.size() * sizeof(_sparse[0]));
  }

public:
  template<typename... Args>
  T& emplace(u32 id, Args&&... args) {
    kawa_assert((size_t)id < _sparse.size(), "Sparse id out of range");
    auto& sparse_id = _sparse[id];
    if (sparse_id != (u32)-1) {
      _dense[sparse_id] = T(std::forward<Args>(args)...);
      return _dense[sparse_id];
    }
    const auto idx = (u32)_dense.size();
    _inverse.push_back(id);
    T& obj = _dense.emplace_back(std::forward<Args>(args)...);
    sparse_id = idx;
    return obj;
  }

  void clear() {
    _dense.clear();
    _inverse.clear();
    memset(_sparse.data(), 0xFF, _sparse.size() * sizeof(_sparse[0]));
  }

  void remove(u32 id) {
    if (_dense.empty()) {
      return;
    }
    if ((size_t)id >= _sparse.size()) {
      return;
    }
    const auto sparse_id = _sparse[id];
    if (sparse_id == (u32)-1) {
      return;
    }
    const u32 last_id = _inverse.back();
    _sparse[last_id] = sparse_id;
    _sparse[id] = (u32)-1;
    std::swap(_inverse.back(), _inverse[sparse_id]);
    std::swap(_dense.back(), _dense[sparse_id]);
    _inverse.pop_back();
    _dense.pop_back();
  }

public:
  T& operator[](u32 id) {
    kawa_assert(has_entry(id));
    return _dense[_sparse[id]];
  }

  const T& operator[](u32 id) const {
    kawa_assert(has_entry(id));
    return _dense[_sparse[id]];
  }

public:
  bool has_entry(u32 id) const noexcept { return _sparse[id] != (u32)-1; }

  size_t size() const noexcept { return _dense.size(); }

  size_t capacity() const noexcept { return _sparse.size(); }

  bool is_full() const noexcept { return _dense.size() == _sparse.size(); }

  NullInt<u32, (u32)-1> find_spot() const noexcept {
    u32 pos = 0;
    while (pos < capacity() && has_entry(pos)) {
      ++pos;
    }
    return pos == capacity() ? (u32)-1 : pos;
  }

  Span<const u32> dense_ids() const noexcept { return {_inverse.data(), _inverse.size()}; }

  Span<T> dense() noexcept { return {_dense.data(), _dense.size()}; }

  Span<const T> dense() const noexcept { return {_dense.data(), _dense.size()}; }

private:
  Vec<u32> _inverse;
  Vec<T> _dense;
  UnqArray<u32> _sparse;
};

} // namespace kawa
