"""AlgoMotion semantic tracing SDK. No GUI or third-party dependencies.

Set AM_TRACE_PATH to choose the JSONL output file. Normal stdout is untouched.
Every successful operation publishes an immutable snapshot of one structure.
"""
import inspect
import json
import os

MAX_NODES = 128


def _integer(value):
    if type(value) is not int or not -(2 ** 31) <= value < 2 ** 31:
        raise ValueError("structure values must be signed 32-bit integers")
    return value


class _Recorder:
    def __init__(self):
        self.path = None
        self.stream = None
        self.seq = 0
        self.structures = 0

    def emit(self, event):
        path = os.environ.get("AM_TRACE_PATH", "algomotion.jsonl")
        if self.path != path:
            if self.stream:
                self.stream.close()
            self.path, self.seq, self.structures = path, 0, self.structures
            self.stream = open(path, "w", encoding="utf-8")
        if self.seq >= int(os.environ.get("AM_MAX_EVENTS", "20000")):
            raise RuntimeError("AlgoMotion event limit reached")
        frame = inspect.currentframe().f_back
        try:
            while frame and frame.f_code.co_filename == __file__:
                frame = frame.f_back
            source = {"file": frame.f_code.co_filename if frame else "",
                      "line": frame.f_lineno if frame else 0}
        finally:
            del frame
        self.seq += 1
        event.update(version=1, seq=self.seq, source=source)
        self.stream.write(json.dumps(event, ensure_ascii=False, separators=(",", ":")) + "\n")
        self.stream.flush()


_recorder = _Recorder()


def watch(name, value):
    """Record an explicit scalar observation at the calling source line."""
    if not isinstance(name, str) or not name or len(name) > 80:
        raise ValueError("watch name must contain 1..80 characters")
    if type(value) not in (int, bool, str) or (isinstance(value, str) and len(value) > 256):
        raise ValueError("watch supports integers, booleans and strings up to 256 characters")
    if type(value) is int:
        _integer(value)
    _recorder.emit({"kind": "watch", "name": name, "value": value})


class _Structure:
    def __init__(self, name, kind):
        if not isinstance(name, str) or not name or len(name) > 80:
            raise ValueError("structure name must contain 1..80 characters")
        _recorder.structures += 1
        if _recorder.structures > 16:
            raise ValueError("at most 16 structures per execution")
        self.id = "s" + str(_recorder.structures)
        self.name, self.kind, self._serial = name, kind, 0

    def _node(self, value):
        value = _integer(value)
        self._serial += 1
        return {"id": "n" + str(self._serial), "value": value}

    def _state(self):
        return {"id": self.id, "name": self.name, "type": self.kind,
                "nodes": [], "edges": []}

    def _emit(self, op, focus=(), **detail):
        _recorder.emit({"kind": "structure", "op": op, "structure": self.id,
                        "state": self._state(), "focus": list(focus), "detail": detail})


class SeqList(_Structure):
    def __init__(self, name="list"):
        super().__init__(name, "seq_list")
        self._data, self.capacity = [], 1
        self._emit("create")

    def __len__(self):
        return len(self._data)

    def _state(self):
        result = super()._state()
        result.update(nodes=self._data, capacity=self.capacity, size=len(self))
        return result

    def _index(self, index, insert=False):
        if type(index) is not int or not 0 <= index < len(self) + int(insert):
            raise IndexError("index out of range (indices are zero-based)")

    def insert(self, index, value):
        self._index(index, True)
        if len(self) >= MAX_NODES:
            raise OverflowError("structure node limit reached")
        node = self._node(value)
        moved = len(self) - index
        old_capacity = self.capacity
        self._data.insert(index, node)
        if len(self) > self.capacity:
            self.capacity = min(MAX_NODES, self.capacity * 2)
        self._emit("insert", [node["id"]], index=index, moved=moved,
                   old_capacity=old_capacity)

    def append(self, value):
        self.insert(len(self), value)

    def erase(self, index):
        self._index(index)
        node = self._data.pop(index)
        self._emit("erase", [node["id"]], index=index, moved=len(self) - index)
        return node["value"]

    def get(self, index):
        self._index(index)
        node = self._data[index]
        self._emit("read", [node["id"]], index=index)
        return node["value"]

    def set(self, index, value):
        self._index(index)
        self._data[index]["value"] = _integer(value)
        self._emit("write", [self._data[index]["id"]], index=index)


class LinkedList(_Structure):
    def __init__(self, name="links"):
        super().__init__(name, "linked_list")
        self._head, self._size = None, 0
        self._emit("create")

    def __len__(self):
        return self._size

    def _index(self, index, insert=False):
        if type(index) is not int or not 0 <= index < len(self) + int(insert):
            raise IndexError("index out of range (indices are zero-based)")

    def _at(self, index):
        current = self._head
        for _ in range(index):
            current = current["next"]
        return current

    def _state(self):
        result = super()._state()
        nodes, edges, current = [], [], self._head
        while current:
            nodes.append({"id": current["id"], "value": current["value"]})
            if current["next"]:
                edges.append({"from": current["id"], "to": current["next"]["id"], "slot": "next"})
            current = current["next"]
        result.update(nodes=nodes, edges=edges, size=self._size)
        return result

    def insert(self, index, value):
        self._index(index, True)
        if len(self) >= MAX_NODES:
            raise OverflowError("structure node limit reached")
        node = self._node(value)
        if index == 0:
            node["next"], self._head = self._head, node
        else:
            previous = self._at(index - 1)
            node["next"], previous["next"] = previous["next"], node
        self._size += 1
        self._emit("insert", [node["id"]], index=index, traversed=index, moved=0)

    def append(self, value):
        self.insert(len(self), value)

    def erase(self, index):
        self._index(index)
        if index == 0:
            node = self._head
            self._head = node["next"]
        else:
            previous = self._at(index - 1)
            node = previous["next"]
            previous["next"] = node["next"]
        self._size -= 1
        self._emit("erase", [node["id"]], index=index, traversed=index, moved=0)
        return node["value"]

    def get(self, index):
        self._index(index)
        node = self._at(index)
        self._emit("read", [node["id"]], index=index)
        return node["value"]

    def set(self, index, value):
        self._index(index)
        node = self._at(index)
        node["value"] = _integer(value)
        self._emit("write", [node["id"]], index=index)


class Stack(_Structure):
    def __init__(self, name="stack"):
        _Structure.__init__(self, name, "stack")
        self._data, self.capacity = [], MAX_NODES
        self._emit("create")

    def __len__(self):
        return len(self._data)

    def _state(self):
        result = super()._state()
        result.update(nodes=self._data, capacity=self.capacity, size=len(self))
        return result

    def push(self, value):
        if len(self) >= MAX_NODES:
            raise OverflowError("structure node limit reached")
        node = self._node(value)
        self._data.append(node)
        self._emit("push", [node["id"]])

    def pop(self):
        if not self._data:
            raise IndexError("stack is empty")
        node = self._data.pop()
        self._emit("pop", [node["id"]])
        return node["value"]

    def top(self):
        if not self._data:
            raise IndexError("stack is empty")
        node = self._data[-1]
        self._emit("read", [node["id"]])
        return node["value"]


class Queue(_Structure):
    def __init__(self, name="queue", capacity=8):
        if type(capacity) is not int or not 1 <= capacity <= MAX_NODES:
            raise ValueError("queue capacity must be 1..128")
        super().__init__(name, "queue")
        self.capacity, self.head, self._size = capacity, 0, 0
        self._slots = [None] * capacity
        self._emit("create")

    def __len__(self):
        return self._size

    def _state(self):
        result = super()._state()
        result.update(capacity=self.capacity, head=self.head,
                      tail=(self.head + self._size) % self.capacity, size=self._size,
                      nodes=[dict(n, slot=i) for i, n in enumerate(self._slots) if n])
        return result

    def enqueue(self, value):
        if self._size == self.capacity:
            raise OverflowError("queue is full")
        slot = (self.head + self._size) % self.capacity
        node = self._node(value)
        self._slots[slot] = node
        self._size += 1
        self._emit("enqueue", [node["id"]], slot=slot)

    def dequeue(self):
        if not self._size:
            raise IndexError("queue is empty")
        node = self._slots[self.head]
        self._slots[self.head] = None
        self.head = (self.head + 1) % self.capacity
        self._size -= 1
        self._emit("dequeue", [node["id"]])
        return node["value"]

    def front(self):
        if not self._size:
            raise IndexError("queue is empty")
        node = self._slots[self.head]
        self._emit("read", [node["id"]])
        return node["value"]


class Graph(_Structure):
    def __init__(self, name="graph", directed=False):
        if type(directed) is not bool:
            raise ValueError("directed must be bool")
        super().__init__(name, "graph")
        self.directed, self._nodes, self._edges = directed, {}, []
        self._emit("create")

    def _state(self):
        result = super()._state()
        result.update(nodes=list(self._nodes.values()), edges=self._edges,
                      directed=self.directed, size=len(self._nodes))
        return result

    def _check(self, node):
        if node not in self._nodes:
            raise KeyError("unknown node: " + str(node))

    def add_node(self, value):
        if len(self._nodes) >= MAX_NODES:
            raise OverflowError("structure node limit reached")
        node = self._node(value)
        self._nodes[node["id"]] = node
        self._emit("add_node", [node["id"]])
        return node["id"]

    def add_edge(self, first, second):
        self._check(first)
        self._check(second)
        if first == second:
            raise ValueError("simple graphs do not support self-loops")
        for edge in self._edges:
            if (edge["from"], edge["to"]) == (first, second) or (
                    not self.directed and (edge["to"], edge["from"]) == (first, second)):
                raise ValueError("duplicate edge")
        self._edges.append({"from": first, "to": second, "slot": ""})
        self._emit("add_edge", [first, second])

    def remove_edge(self, first, second):
        self._check(first)
        self._check(second)
        for edge in self._edges:
            if (edge["from"], edge["to"]) == (first, second) or (
                    not self.directed and (edge["to"], edge["from"]) == (first, second)):
                self._edges.remove(edge)
                self._emit("remove_edge", [first, second])
                return
        raise ValueError("edge does not exist")

    def remove_node(self, node):
        self._check(node)
        self._edges = [e for e in self._edges if node not in (e["from"], e["to"])]
        del self._nodes[node]
        self._emit("remove_node", [node])

    def visit(self, node):
        self._check(node)
        self._emit("visit", [node])

    def set(self, node, value):
        self._check(node)
        self._nodes[node]["value"] = _integer(value)
        self._emit("write", [node])


class BinaryTree(Graph):
    def __init__(self, name="tree"):
        _Structure.__init__(self, name, "tree")
        self.directed, self._nodes, self._edges = True, {}, []
        self._emit("create")

    def link(self, parent, side, child):
        self._check(parent)
        self._check(child)
        if side not in ("left", "right"):
            raise ValueError("side must be left or right")
        if any(e["to"] == child for e in self._edges):
            raise ValueError("child already has a parent")
        if any(e["from"] == parent and e["slot"] == side for e in self._edges):
            raise ValueError("child slot is occupied; unlink first")
        descendants, pending = set(), [child]
        while pending:
            node = pending.pop()
            descendants.add(node)
            pending.extend(e["to"] for e in self._edges if e["from"] == node)
        if parent in descendants:
            raise ValueError("link would create a cycle")
        self._edges.append({"from": parent, "to": child, "slot": side})
        self._emit("link", [parent, child], side=side)

    def unlink(self, parent, side):
        self._check(parent)
        for edge in self._edges:
            if edge["from"] == parent and edge["slot"] == side:
                self._edges.remove(edge)
                self._emit("unlink", [parent, edge["to"]], side=side)
                return
        raise ValueError("child slot is empty")

    def delete_subtree(self, root):
        self._check(root)
        deleted, pending = set(), [root]
        while pending:
            node = pending.pop()
            deleted.add(node)
            pending.extend(e["to"] for e in self._edges if e["from"] == node)
        self._edges = [e for e in self._edges if e["from"] not in deleted and e["to"] not in deleted]
        self._nodes = {key: node for key, node in self._nodes.items() if key not in deleted}
        self._emit("delete_subtree", sorted(deleted))

    def add_edge(self, *args):
        raise TypeError("use BinaryTree.link(parent, side, child)")

    def remove_node(self, *args):
        raise TypeError("use BinaryTree.delete_subtree(node)")

    def remove_edge(self, *args):
        raise TypeError("use BinaryTree.unlink(parent, side)")
