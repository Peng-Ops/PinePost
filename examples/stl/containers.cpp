// STL 形状的容器：只 include 一个头文件，容器名字与标准库相同。
// 需要选择 C++ 语言运行；这是本示例与 Python 版不同的地方（Python 用自动推断模式）。
#include <algomotion>
#include <cstdio>

using namespace algomotion;

int main() {
    // 顺序表：元素搬移由索引位置决定
    vector<int> values = {12, 24, 24, 48};
    values.set_name("values");
    values.push_back(7);
    values.insert(values.begin() + 1, 99);
    values[2] = 36;
    values.erase(values.begin());

    // 单链表：真实 next 链接，按索引定位 O(n)
    list<int> links(show);
    links.set_name("links");
    links.push_back(10);
    links.push_back(20);
    links.push_front(5);
    links.set(2, 21);
    links.erase(1);

    // 栈：只公开 push/pop/top
    stack<int> stack(show);
    stack.set_name("stack");
    stack.push(1);
    stack.push(2);
    stack.pop();

    // 循环队列：固定槽位，head/size 区分空与满
    queue<int> queue(3, show);
    queue.set_name("queue");
    queue.enqueue(1);
    queue.enqueue(2);
    int first = queue.dequeue();
    queue.enqueue(3);
    queue.enqueue(4);

    watch("first", first);
    std::printf("Result: %d %d %d\n", static_cast<int>(values.size()),
                static_cast<int>(links.size()), first);
    return 0;
}
