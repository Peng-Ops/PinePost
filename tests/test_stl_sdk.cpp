// Invariant and limit checks for the <algomotion> STL-shaped containers.
// The trace file written via AM_TRACE_PATH is checked for protocol basics.
#include <algomotion>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template <class F>
void rejects(F operation) {
    bool rejected = false;
    try { operation(); } catch (const std::exception&) { rejected = true; }
    require(rejected, "expected an invalid operation to throw");
}

int main() {
    try {
        algomotion::vector<int> values = {1, 2, 3};
        values.push_back(4);
        values.insert(values.begin() + 1, 9);
        require(values.size() == 5 && values[1] == 9, "vector insert");
        values[2] = 7;
        require(values[2] == 7, "vector write through proxy");
        values[0] += 1;  // second proxy write: also carries the caller address
        values.erase(values.begin());
        values.pop_back();
        require(values.size() == 3 && values[0] == 9, "vector erase/pop");
        algomotion::vector<int> empty_vector;
        rejects([&] { empty_vector.pop_back(); });
        rejects([&] { empty_vector.erase(empty_vector.begin()); });

        algomotion::list<int> links(algomotion::show);
        links.push_back(10);
        links.push_back(20);
        links.push_front(5);
        require(links.size() == 3 && links.get(0) == 5 && links.get(2) == 20, "list order");
        links.set(2, 21);
        require(links.get(2) == 21, "list write");
        require(links.erase(1) == 10 && links.size() == 2, "list erase");
        rejects([&] { links.get(5); });
        rejects([&] { links.erase(9); });

        algomotion::stack<int> stack(algomotion::show);
        rejects([&] { stack.pop(); });
        rejects([&] { stack.top(); });
        stack.push(1);
        stack.push(2);
        require(stack.top() == 2, "stack top");
        require(stack.pop() == 2 && stack.pop() == 1, "stack order");
        rejects([&] { stack.pop(); });

        rejects([] { algomotion::queue<int> invalid(0); });
        rejects([] { algomotion::queue<int> invalid(129); });
        algomotion::queue<int> queue(2, algomotion::show);
        rejects([&] { queue.dequeue(); });
        rejects([&] { queue.front(); });
        queue.enqueue(1);
        queue.enqueue(2);
        rejects([&] { queue.enqueue(3); });
        require(queue.front() == 1 && queue.dequeue() == 1, "queue front");
        queue.enqueue(3);
        require(queue.dequeue() == 2 && queue.dequeue() == 3, "queue wraparound");

        // Hidden structures must not shorten the trace or crash.
        algomotion::vector<int> hidden(algomotion::hide);
        hidden.push_back(99);
        hidden.push_back(100);

        algomotion::watch("done", 1);
        algomotion::watch("flag", true);
        algomotion::watch("text", "escaped \":\\\n");
        std::printf("STL container invariants passed.\n");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    const char* path = std::getenv("AM_TRACE_PATH");
    if (!path || !*path) return 0;
    std::ifstream trace(path);
    require(bool(trace), "trace file was not written");
    std::string line;
    int expected = 1;
    int writes = 0;
    while (std::getline(trace, line)) {
        if (line.empty()) continue;
        require(line.find("\"version\":1") != std::string::npos, "protocol version");
        const std::string seq = "\"seq\":" + std::to_string(expected);
        require(line.find(seq) != std::string::npos, "seq must be continuous from 1");
        ++expected;
        if (line.find("\"op\":\"write\"") != std::string::npos &&
            line.find("\"pc\":") != std::string::npos) {
            ++writes;
        }
    }
    require(expected > 15, "expected a meaningful number of events");
    // Writes through operator[] must carry the caller address; the desktop
    // runner turns it into a source line (end-to-end check in validation.md).
    require(writes >= 2, "write events should carry the caller pc before resolution");
    std::printf("Protocol basics passed (%d events).\n", expected - 1);
    return 0;
}
