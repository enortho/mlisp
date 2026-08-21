#pragma once

struct lptr {
  int i;
  explicit lptr(int i) : i{i} {};

  auto operator()() const -> int { return i; }
  bool operator==(const lptr &) const = default;
};