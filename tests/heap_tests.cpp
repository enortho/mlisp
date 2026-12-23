#include <gtest/gtest.h>
#include "heap.h"
#include "eval_one.h"

TEST(ValueEqual, IgnoresReachable) {
  Heap heap;
  Val a = Val::nil;
  Val b = Val::nil;
  a.reachable = false;
  b.reachable = true;
  EXPECT_TRUE(heap.value_equal(a,b));
  EXPECT_TRUE(heap.value_equal(b,a));
}