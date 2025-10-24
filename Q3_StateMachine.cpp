#include "Q3_StateMachine.h"
#include <cassert>

namespace sm {

DefaultTimer::DefaultTimer() = default;

DefaultTimer::~DefaultTimer() {
    cancel();
}

void DefaultTimer::start(std::chrono::milliseconds dur, std::function<void()> cb) {
    cancel(); // Ensure only one worker
    canceled_.store(false);
    // Copy dur and cb into the thread by value
    worker_ = std::thread([this, dur, cb]() {
        auto start = std::chrono::steady_clock::now();
        while (!canceled_.load()) {
            if (std::chrono::steady_clock::now() - start >= dur) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (!canceled_.load()) cb();
    });
}

void DefaultTimer::cancel() {
    canceled_.store(true);
    if (worker_.joinable()) worker_.join(); // No request_stop() with std::thread
}

void IState::handle(StateMachine& m, Event ev) {
    m.logUnexpected(ev);
}

StateMachine::StateMachine(std::shared_ptr<ITimer> timer)
    : timer_(std::move(timer)) {
    transitionTo(std::make_unique<Startup>());
}

void StateMachine::dispatch(Event ev) {
    assert(state_);
    state_->handle(*this, ev);
}

void StateMachine::transitionTo(std::unique_ptr<IState> st) {
    if (state_) state_->onExit(*this);
    state_ = std::move(st);
    if (state_) state_->onEnter(*this);
}

void StateMachine::logInfo(const std::string& msg) {
    std::lock_guard lk(io_);
    std::cout << msg << std::endl;
}

void StateMachine::logUnexpected(Event ev) {
    logInfo(std::string("Unexpected '") + toString(ev) + "' in " + state_->name());
}

const char* toString(Event ev) {
    switch (ev) {
        case Event::SystemOnline: return "SystemOnline";
        case Event::TransactionReceived: return "TransactionReceived";
        case Event::TransactionComplete: return "TransactionComplete";
        case Event::SystemError: return "SystemError";
        case Event::Timeout30s: return "Timeout30s";
    }
    return "Unknown";
}

void Startup::handle(StateMachine& m, Event ev) {
    switch (ev) {
        case Event::SystemOnline: // Reasoning: online → ready for work
            m.logInfo("System online");
            m.transitionTo(std::make_unique<Pending>());
            break;
        case Event::SystemError:
            m.logInfo("System error (Startup)");
            break;
        default:
            m.logUnexpected(ev);
            break;
    }
}

void Pending::handle(StateMachine& m, Event ev) {
    switch (ev) {
        case Event::TransactionReceived: // Reasoning: a new job moves us into active processing
            m.logInfo("Transaction received");
            m.transitionTo(std::make_unique<Transacting>(m.timer()));
            break;
        case Event::SystemError:
            m.logInfo("System error (Pending)");
            break;
        default:
            m.logUnexpected(ev);
            break;
    }
}

void Transacting::onEnter(StateMachine& m) {
    // Reasoning: start a 30s guard; on expiry we self‑dispatch Timeout30s back to Pending.
    timer_->start(std::chrono::seconds(30), [&m] { m.dispatch(Event::Timeout30s); });
}

void Transacting::onExit(StateMachine& m) {
    (void)m;
    timer_->cancel(); // Reasoning: cancel to avoid late callbacks.
}

void Transacting::handle(StateMachine& m, Event ev) {
    switch (ev) {
        case Event::TransactionComplete: // Reasoning: normal completion returns to idle
            m.logInfo("Transaction complete");
            m.transitionTo(std::make_unique<Pending>());
            break;
        case Event::Timeout30s: // Reasoning: timed out → drop to Pending for retry/next
            m.logInfo("Timeout");
            m.transitionTo(std::make_unique<Pending>());
            break;
        case Event::SystemError: // Reasoning: on error, also return to a safe idle state
            m.logInfo("System error (Transacting)");
            m.transitionTo(std::make_unique<Pending>());
            break;
        default:
            m.logUnexpected(ev);
            break;
    }
}

} // namespace sm
