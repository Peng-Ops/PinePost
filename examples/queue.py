import algomotion as am

queue = am.Queue("Ring", 4)
for value in [10, 20, 30, 40]:
    queue.enqueue(value)
am.watch("removed", queue.dequeue())
am.watch("removed", queue.dequeue())
# Reuse slots 0 and 1. head == tail can mean full: consult size.
queue.enqueue(50)
queue.enqueue(60)
am.watch("front", queue.front())
while len(queue):
    print(queue.dequeue())
