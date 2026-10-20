import algomotion as am

stack = am.Stack("Stack")
for value in [10, 20, 30]:
    stack.push(value)
am.watch("top", stack.top())
while len(stack):
    popped = stack.pop()
    am.watch("popped", popped)
    print("popped:", popped)
stack.push(40)
