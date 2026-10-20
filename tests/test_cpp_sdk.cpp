#include "algomotion.hpp"
#include <functional>
#include <iostream>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void rejects(const std::function<void()>& operation) {
    bool rejected = false;
    try { operation(); } catch (const std::exception&) { rejected = true; }
    require(rejected, "expected an invalid operation to throw");
}

int main() {
    try {
        am::SeqList array;
        rejects([&] { array.erase(0); });
        for (int i = 0; i < 128; ++i) array.append(i);
        rejects([&] { array.append(129); });
        rejects([&] { array.insert(-1, 2); });
        require(array.get(127) == 127 && array.size() == 128, "array changed after rejection");

        am::LinkedList links;
        for (int i = 0; i < 20; ++i) links.insert(0, i);
        for (int i = 19; i >= 0; --i) require(links.erase(0) == i, "linked order");
        rejects([&] { links.get(0); });
        links.append(7); links.set(0, 8); require(links.get(0) == 8, "linked write");

        am::Stack stack;
        rejects([&] { stack.pop(); });
        stack.push(1); stack.push(2); require(stack.top() == 2, "stack top");
        require(stack.pop() == 2 && stack.pop() == 1, "stack order");
        rejects([&] { stack.top(); });

        rejects([] { am::Queue invalid("bad", 0); });
        am::Queue queue("Q", 2);
        rejects([&] { queue.dequeue(); });
        queue.enqueue(1); queue.enqueue(2);
        rejects([&] { queue.enqueue(3); });
        require(queue.dequeue() == 1, "queue front"); queue.enqueue(3);
        require(queue.front() == 2 && queue.dequeue() == 2 && queue.dequeue() == 3, "queue wraparound");

        am::BinaryTree tree;
        auto a = tree.add_node(1), b = tree.add_node(2), c = tree.add_node(3);
        tree.link(a, "left", b);
        rejects([&] { tree.link(b, "left", a); });
        rejects([&] { tree.link(c, "left", b); });
        rejects([&] { tree.link(a, "left", c); });
        tree.link(b, "right", c); tree.unlink(a, "left"); tree.link(a, "right", b);
        tree.delete_subtree(b); rejects([&] { tree.visit(c); }); tree.visit(a);

        am::Graph graph;
        auto x = graph.add_node(5), y = graph.add_node(5);
        graph.add_edge(x, y);
        rejects([&] { graph.add_edge(y, x); });
        rejects([&] { graph.add_edge(x, x); });
        graph.remove_edge(y, x); graph.add_edge(x, y); graph.remove_node(x);
        rejects([&] { graph.remove_edge(y, x); }); graph.visit(y);
        am::Graph directed("D", true);
        auto p = directed.add_node(1), q = directed.add_node(2);
        directed.add_edge(p, q); directed.add_edge(q, p);
        rejects([&] { directed.add_edge(p, q); });
        AM_STEP(am::watch("escaped", "quote: \" slash: \\ newline:\n"));
        std::cout << "Six C++ structure invariant scenarios passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
}
