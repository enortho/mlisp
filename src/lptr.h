#pragma once

struct lptr {
  const static lptr null;
  int i;
  explicit lptr(int i);
  lptr(const lptr& other); // copy constructor
  lptr& operator=(const lptr &other);
  bool is_null() const;

  auto operator()() const -> int { return i; }
  bool operator==(const lptr &) const = default;
};