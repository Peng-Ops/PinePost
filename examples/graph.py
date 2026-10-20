import algomotion as am

graph = am.Graph("Directed", directed=True)
a = graph.add_node(1)
b = graph.add_node(2)
c = graph.add_node(3)
d = graph.add_node(4)
graph.add_edge(a, b)
graph.add_edge(b, a)
graph.add_edge(a, c)
graph.add_edge(b, d)
graph.add_edge(c, d)
for node in [a, b, c, d]:
    graph.visit(node)
graph.remove_edge(a, c)
graph.remove_node(b)

other = am.Graph("Undirected")
x = other.add_node(7)
y = other.add_node(7)
other.add_edge(x, y)
print("Graph changes recorded")
