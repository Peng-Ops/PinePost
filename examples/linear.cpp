#include "algomotion.hpp"
#include <iostream>

int main() {
    am::SeqList array = AM_STEP(am::SeqList("Array"));
    am::LinkedList links = AM_STEP(am::LinkedList("Links"));
    for (int value : {12, 24, 24, 48}) {
        AM_WATCH(value);
        AM_STEP(array.append(value));
        AM_STEP(links.append(value));
    }
    AM_STEP(array.insert(1, 99));
    AM_STEP(links.insert(1, 99));
    AM_STEP(array.set(2, 36));
    AM_STEP(links.set(2, 36));
    AM_STEP(array.erase(0));
    AM_STEP(links.erase(0));
    int result = AM_STEP(links.get(1));
    AM_WATCH(result);
    std::cout << "Result: " << result << '\n';
}
