#include "algomotion.hpp"
#include <iostream>

int main() {
    am::Stack stack = AM_STEP(am::Stack("Stack"));
    for (int value : {10, 20, 30}) AM_STEP(stack.push(value));
    AM_STEP(am::watch("top", stack.top()));
    while (stack.size()) {
        int popped = AM_STEP(stack.pop());
        AM_WATCH(popped);
        std::cout << "popped: " << popped << '\n';
    }
    AM_STEP(stack.push(40));
}
