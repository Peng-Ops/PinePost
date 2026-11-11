# 自动推断示例：不需要 import algomotion，也不需要任何标记。
# 打开「工具设置 → Python 自动推断」后运行本示例。
values = [12, 24, 24, 48]
values.append(7)
values.insert(1, 99)
values[2] = 36
values.pop(0)


class Node:
    def __init__(self, value, next_node=None):
        self.value = value
        self.next = next_node


head = Node(10)
head = Node(20, head)
head = Node(30, head)
found = head.next.value
head = head.next

print("Result:", sum(values), found)
