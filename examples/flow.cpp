#include "algomotion.hpp"
#include <iostream>

int main() {
    am::SeqList source = AM_STEP(am::SeqList("Source"));
    am::Queue queue = AM_STEP(am::Queue("Buffer", 4));
    am::Stack stack = AM_STEP(am::Stack("Reverse"));
    for (int value : {11, 22, 33}) AM_STEP(source.append(value));
    while (source.size()) {
        int current = AM_STEP(source.erase(0));
        AM_WATCH(current);
        AM_STEP(queue.enqueue(current));
    }
    while (queue.size()) {
        int current = AM_STEP(queue.dequeue());
        AM_WATCH(current);
        AM_STEP(stack.push(current));
    }
    while (stack.size()) {
        int current = AM_STEP(stack.pop());
        AM_WATCH(current);
        std::cout << current << '\n';
    }
}
