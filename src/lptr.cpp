#include "lptr.h"
constexpr int null_sentinel = -1;
const lptr lptr::null = lptr(null_sentinel);

lptr::lptr(int i) : i{i} {};
lptr::lptr(const lptr &other) : i{other.i} {}
lptr& lptr::operator=(const lptr &other) {
  if (*this == other) return *this;
  i = other.i;
  return *this;
}

bool lptr::is_null() const {
  return i == null_sentinel;
}