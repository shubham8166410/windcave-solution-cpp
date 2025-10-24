#include "../Q2_ObjectProfiler.h"
#include "TestRunner.h"
#include <memory>
struct Foo : public ObjectProfiler<Foo> { int v = 0; };
struct Bar : public ObjectProfiler<Bar> { double d = 0.0; };

TEST_SUITE(Q2_Profiler_Counters) {
    int startFoo = (int)Foo::totalConstructed();
    { Foo a; Foo b; EXPECT_EQ((int)Foo::liveCount(), 2); }
    EXPECT_EQ((int)Foo::liveCount(), 0);
    EXPECT_EQ((int)Foo::totalConstructed(), startFoo + 2);
}

TEST_SUITE(Q2_Profiler_HeapVsStack) {
    Foo s; EXPECT_FALSE(s.isHeap());
    auto p = std::make_unique<Foo>(); EXPECT_TRUE(p->isHeap());
}

TEST_SUITE(Q2_Profiler_Size) {
    EXPECT_TRUE(Foo::objectSize() >= sizeof(int));
    EXPECT_TRUE(Bar::objectSize() >= sizeof(double));
}
