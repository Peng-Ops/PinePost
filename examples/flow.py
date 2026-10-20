import algomotion as am

source = am.SeqList("Source")
queue = am.Queue("Buffer", 4)
stack = am.Stack("Reverse")
for value in [11, 22, 33]:
    source.append(value)
while len(source):
    current = source.erase(0)
    am.watch("current", current)
    queue.enqueue(current)
while len(queue):
    current = queue.dequeue()
    am.watch("current", current)
    stack.push(current)
while len(stack):
    current = stack.pop()
    am.watch("current", current)
    print(current)
