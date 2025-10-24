#include "Q3_StateMachine.h"
#include <thread>

int main() {
    using namespace sm;
    StateMachine m;
    m.dispatch(Event::SystemOnline);
    m.dispatch(Event::TransactionReceived);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    m.dispatch(Event::TransactionComplete);
    m.dispatch(Event::TransactionReceived);
    return 0;
}
