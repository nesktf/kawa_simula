#pragma once

#include "core.hpp"

#include <utility>

namespace kawa {

struct FreelistHandle {
public:
  static constexpr FreelistHandle null() noexcept { return {}; }

public:
  constexpr bool operator==(const FreelistHandle&) const noexcept = default;

  constexpr bool is_null() const noexcept { return (*this) == null(); }

public:
  u32 index = 0xFFFFFFFF;
  u32 generation = 0;
};

template<typename T>
class Freelist {
private:
  static constexpr u32 NO_NEXT = 0xFFFFFFFF;
  static constexpr size_t INITIAL_CAP = 64;

  struct Slot {
    alignas(T) u8 storage[sizeof(T)];
    u32 generation = 1;
    u32 next = NO_NEXT;
    bool occupied = false;

    Slot() noexcept = default;

    ~Slot() noexcept {
      if (occupied) {
        std::destroy_at(reinterpret_cast<T*>(storage));
        occupied = false;
      }
    }

    Slot(Slot&& other) noexcept(std::is_nothrow_move_constructible_v<T>) :
        generation(other.generation), next(other.next), occupied(other.occupied) {
      if (other.occupied) {
        new (reinterpret_cast<T*>(storage)) T(std::move(*reinterpret_cast<T*>(other.storage)));
        std::destroy_at(reinterpret_cast<T*>(other.storage));
        other.occupied = false;
      }
    }

    Slot& operator=(Slot&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                           std::is_nothrow_destructible_v<T>) {
      if (this != &other) {
        if (occupied) {
          std::destroy_at(reinterpret_cast<T*>(storage));
          occupied = false;
        }

        generation = other.generation;
        next = other.next;
        occupied = other.occupied;

        if (other.occupied) {
          new (reinterpret_cast<T*>(storage)) T(std::move(*reinterpret_cast<T*>(other.storage)));
          std::destroy_at(reinterpret_cast<T*>(other.storage));
          other.occupied = false;
        }
      }
      return *this;
    }

    NTF_NO_COPY(Slot);
  };

public:
  Freelist() {
    if constexpr (INITIAL_CAP > 0) {
      _slots.reserve(INITIAL_CAP);
    }
  }

  ~Freelist() noexcept { clear(); }

  Freelist(Freelist&& other) noexcept :
      _slots(std::move(other._slots)), _free_head(std::exchange(other._free_head, NO_NEXT)),
      _count(std::exchange(other._count, 0)) {}

  Freelist& operator=(Freelist&& other) noexcept {
    if (this != &other) {
      clear();
      _slots = std::move(other._slots);
      _free_head = std::exchange(other._free_head, NO_NEXT);
      _count = std::exchange(other._count, 0);
    }
    return *this;
  }

  NTF_NO_COPY(Freelist);

public:
  template<typename... Args>
  FreelistHandle emplace(Args&&... args) {
    if (_free_head == NO_NEXT) {
      _grow();
    }

    const u32 slot_idx = _free_head;
    auto& slot = _slots[slot_idx];
    _free_head = slot.next;
    slot.next = NO_NEXT;
    slot.occupied = true;

    new (reinterpret_cast<T*>(slot.storage)) T(std::forward<Args>(args)...);
    ++_count;

    return FreelistHandle{slot_idx, slot.generation};
  }

  FreelistHandle insert(T&& value) { return emplace(std::move(value)); }

  bool has(FreelistHandle handle) const noexcept {
    if (handle.index >= _slots.size()) {
      return false;
    }
    const auto& slot = _slots[handle.index];
    return slot.occupied && slot.generation == handle.generation;
  }

  NullRef<T> get(FreelistHandle handle) noexcept {
    if (!has(handle)) {
      return nullptr;
    }
    auto& slot = _slots[handle.index];
    return &_get_clean(slot);
  }

  NullRef<const T> get(FreelistHandle handle) const noexcept {
    if (!has(handle)) {
      return nullptr;
    }
    const auto& slot = _slots[handle.index];
    return &_get_clean(slot);
  }

  bool remove(FreelistHandle handle) noexcept {
    if (!has(handle)) {
      return false;
    }

    const u32 slot_idx = handle.index;
    auto& slot = _slots[slot_idx];

    std::destroy_at(&_get_clean(slot));
    slot.occupied = false;
    ++slot.generation;
    if (slot.generation == 0) {
      slot.generation = 1;
    }

    slot.next = _free_head;
    _free_head = slot_idx;
    --_count;

    return true;
  }

  template<typename F>
  void for_each(F&& f) {
    for (u32 i = 0; i < _slots.size(); ++i) {
      auto& slot = _slots[i];
      if (slot.occupied) {
        f(_get_clean(slot), FreelistHandle{i, slot.generation});
      }
    }
  }

  template<typename F>
  void for_each(F&& f) const {
    for (u32 i = 0; i < _slots.size(); ++i) {
      auto& slot = _slots[i];
      if (slot.occupied) {
        f(_get_clean(slot), FreelistHandle{i, slot.generation});
      }
    }
  }

  void clear() noexcept {
    for (auto& slot : _slots) {
      if (slot.occupied) {
        std::destroy_at(&_get_clean(slot));
        slot.occupied = false;
        ++slot.generation;
        if (slot.generation == 0) {
          slot.generation = 1;
        }
      }
    }
    _slots.clear();
    _free_head = NO_NEXT;
    _count = 0;
  }

  size_t size() const noexcept { return _count; }

  bool empty() const noexcept { return _count == 0; }

  size_t capacity() const noexcept { return _slots.size(); }

public:
  T& operator[](FreelistHandle handle) {
    ntvb_assert(has(handle));
    return _get_clean(_slots[handle.index]);
  }

  const T& operator[](FreelistHandle handle) const {
    ntvb_assert(has(handle));
    return _get_clean(_slots[handle.index]);
  }

private:
  void _grow() {
    const size_t old_size = _slots.size();
    const size_t batch = (old_size == 0) ? std::max<size_t>(INITIAL_CAP, 1) : old_size;
    const size_t new_size = old_size + batch;

    _slots.resize(new_size);

    for (size_t i = old_size; i < new_size; ++i) {
      auto& slot = _slots[i];
      slot.generation = 1;
      slot.occupied = false;
      const u32 next_idx = static_cast<u32>(i + 1);
      slot.next = (i + 1 < new_size) ? next_idx : _free_head;
    }

    _free_head = static_cast<u32>(old_size);
  }

  static T& _get_clean(Slot& slot) noexcept {
    return *std::launder(reinterpret_cast<T*>(slot.storage));
  }

  static const T& _get_clean(const Slot& slot) noexcept {
    return *std::launder(reinterpret_cast<const T*>(slot.storage));
  }

private:
  Vec<Slot> _slots;
  u32 _free_head = NO_NEXT;
  size_t _count = 0;
};

} // namespace kawa
