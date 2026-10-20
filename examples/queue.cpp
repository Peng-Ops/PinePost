#include "algomotion.hpp"
#include <iostream>

int main() {
    am::Queue queue = AM_STEP(am::Queue("Ring", 4));
    for (int value : {10, 20, 30, 40}) AM_STEP(queue.enqueue(value));
    AM_STEP(am::watch("removed", queue.dequeue()));
    AM_STEP(am::watch("removed", queue.dequeue()));
    AM_STEP(queue.enqueue(50));
    AM_STEP(queue.enqueue(60));
    AM_STEP(am::watch("front", queue.front()));
    while (queue.size()) std::cout << AM_STEP(queue.dequeue()) << '\n';
}
