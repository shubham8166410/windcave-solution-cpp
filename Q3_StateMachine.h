#pragma once
#include <memory>
#include <string>
#include <iostream>
#include <functional>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>

namespace sm {

enum class Event { SystemOnline, TransactionReceived, TransactionComplete, SystemError, Timeout30s };

struct ITimer {
    virtual ~ITimer() = default;
    virtual void start(std::chrono::milliseconds dur, std::function<void()> cb) = 0;
    virtual void cancel() = 0;
};

class DefaultTimer : public ITimer {
    public:
        DefaultTimer();
        ~DefaultTimer() override;
        void start(std::chrono::milliseconds dur, std::function<void()> cb) override;
        void cancel() override;
    private:
        std::thread worker_;             // jthread -> thread for wider macOS support
        std::atomic<bool> canceled_{false};
};

class StateMachine;

class IState {
public:
    virtual ~IState() = default;
    virtual const char* name() const = 0;
    virtual void onEnter(StateMachine&) {}
    virtual void onExit(StateMachine&) {}
    // Reasoning: every state accepts every event; default is "unexpected" for easy debugging.
    virtual void handle(StateMachine&, Event);
};

class Startup : public IState {
public:
    const char* name() const override { return "Startup"; }
    void handle(StateMachine&, Event) override;
};

class Pending : public IState {
public:
    const char* name() const override { return "Pending"; }
    void handle(StateMachine&, Event) override;
};

class Transacting : public IState {
public:
    explicit Transacting(std::shared_ptr<ITimer> t) : timer_(std::move(t)) {}
    const char* name() const override { return "Transacting"; }
    void onEnter(StateMachine&) override;
    void onExit(StateMachine&) override;
    void handle(StateMachine&, Event) override;
private:
    std::shared_ptr<ITimer> timer_;
};

class StateMachine {
public:
    explicit StateMachine(std::shared_ptr<ITimer> timer = std::make_shared<DefaultTimer>());
    void dispatch(Event ev);
    void transitionTo(std::unique_ptr<IState> st);
    void logInfo(const std::string& msg);
    void logUnexpected(Event ev);
    IState* current() const { return state_.get(); }
    std::shared_ptr<ITimer> timer() const { return timer_; }
private:
    std::unique_ptr<IState> state_;
    std::shared_ptr<ITimer> timer_;
    std::mutex io_;
};

const char* toString(Event ev);

}
