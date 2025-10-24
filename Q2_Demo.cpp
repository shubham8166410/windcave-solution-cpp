#include "Q2_ObjectProfiler.h"
#include <memory>

struct A : public ObjectProfiler<A> { int x = 0; };

int main() {
    A a;
    auto p = std::make_unique<A>();
    return 0;
}
