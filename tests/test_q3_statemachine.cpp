#include "../Q3_StateMachine.h"
#include "TestRunner.h"
#include <memory>
using namespace sm;

struct FakeTimer : public ITimer {
    std::function<void()> cb; bool canceled = false;
    void start(std::chrono::milliseconds, std::function<void()> c) override { cb = std::move(c); canceled = false; }
    void cancel() override { canceled = true; }
    void fire() { if (!canceled && cb) cb(); }
};

TEST_SUITE(Q3_SM_StartupToPending) {
    auto t = std::make_shared<FakeTimer>(); StateMachine m(t);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Startup"));
    m.dispatch(Event::SystemOnline);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Pending"));
}

TEST_SUITE(Q3_SM_PendingToTransactingAndComplete) {
    auto t = std::make_shared<FakeTimer>(); StateMachine m(t);
    m.dispatch(Event::SystemOnline); m.dispatch(Event::TransactionReceived);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Transacting"));
    m.dispatch(Event::TransactionComplete);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Pending"));
}

TEST_SUITE(Q3_SM_TimeoutPath) {
    auto t = std::make_shared<FakeTimer>(); StateMachine m(t);
    m.dispatch(Event::SystemOnline); m.dispatch(Event::TransactionReceived);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Transacting"));
    static_cast<FakeTimer*>(t.get())->fire();
    EXPECT_EQ(std::string(m.current()->name()), std::string("Pending"));
}

TEST_SUITE(Q3_SM_ErrorHandling) {
    auto t = std::make_shared<FakeTimer>(); StateMachine m(t);
    m.dispatch(Event::SystemOnline); m.dispatch(Event::TransactionReceived); m.dispatch(Event::SystemError);
    EXPECT_EQ(std::string(m.current()->name()), std::string("Pending"));
}
