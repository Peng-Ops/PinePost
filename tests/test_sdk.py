"""Meaningful SDK invariants and failure cases; creates files only in .runs/."""
import importlib
import json
import os
from pathlib import Path
import random
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "sdk/python"))
import algomotion as am


class SDKTests(unittest.TestCase):
    def setUp(self):
        (ROOT / ".runs").mkdir(exist_ok=True)
        self.folder = tempfile.TemporaryDirectory(dir=ROOT / ".runs")
        self.trace = Path(self.folder.name) / "trace.jsonl"
        os.environ["AM_TRACE_PATH"] = str(self.trace)
        os.environ["AM_MAX_EVENTS"] = "20000"
        am._recorder = am._Recorder()

    def tearDown(self):
        if am._recorder.stream:
            am._recorder.stream.close()
        self.folder.cleanup()

    def events(self):
        return [json.loads(line) for line in self.trace.read_text(encoding="utf-8").splitlines()]

    def values(self, structure):
        return [n["value"] for n in structure._state()["nodes"]]

    def test_array_random_operations_against_reference(self):
        rng, expected, array = random.Random(42), [], am.SeqList()
        for _ in range(160):
            if not expected or rng.random() < .55:
                index, value = rng.randrange(len(expected) + 1), rng.randint(-100, 100)
                array.insert(index, value)
                expected.insert(index, value)
            else:
                index = rng.randrange(len(expected))
                self.assertEqual(array.erase(index), expected.pop(index))
            self.assertEqual(self.values(array), expected)

    def test_linked_list_random_operations_and_edges(self):
        rng, expected, links = random.Random(24), [], am.LinkedList()
        for _ in range(130):
            if not expected or rng.random() < .55:
                index, value = rng.randrange(len(expected) + 1), rng.randint(0, 9)
                links.insert(index, value)
                expected.insert(index, value)
            else:
                index = rng.randrange(len(expected))
                self.assertEqual(links.erase(index), expected.pop(index))
            state = links._state()
            self.assertEqual(self.values(links), expected)
            self.assertEqual(len(state["edges"]), max(0, len(expected) - 1))
            for i, edge in enumerate(state["edges"]):
                self.assertEqual((edge["from"], edge["to"]), (state["nodes"][i]["id"], state["nodes"][i + 1]["id"]))

    def test_invalid_indices_do_not_mutate(self):
        for cls in [am.SeqList, am.LinkedList]:
            structure = cls()
            structure.append(1)
            before = json.dumps(structure._state(), sort_keys=True)
            for action in [lambda: structure.erase(-1), lambda: structure.insert(3, 9), lambda: structure.get(1)]:
                with self.assertRaises(IndexError):
                    action()
            self.assertEqual(json.dumps(structure._state(), sort_keys=True), before)

    def test_duplicate_values_have_distinct_identity(self):
        links = am.LinkedList()
        links.append(7)
        links.append(7)
        nodes = links._state()["nodes"]
        self.assertNotEqual(nodes[0]["id"], nodes[1]["id"])
        survivor = nodes[1]["id"]
        links.erase(0)
        self.assertEqual(links._state()["nodes"][0]["id"], survivor)

    def test_array_capacity_growth_and_movement(self):
        array = am.SeqList()
        for n in range(5):
            array.append(n)
        array.insert(0, 20)
        self.assertEqual(array.capacity, 8)
        self.assertEqual(self.events()[-1]["detail"]["moved"], 5)

    def test_stack_order_and_underflow(self):
        stack = am.Stack()
        with self.assertRaises(IndexError):
            stack.pop()
        for n in [1, 2, 3]:
            stack.push(n)
        self.assertEqual(stack.top(), 3)
        self.assertEqual([stack.pop() for _ in range(3)], [3, 2, 1])
        with self.assertRaises(IndexError):
            stack.top()

    def test_queue_wraparound_and_full(self):
        queue = am.Queue(capacity=3)
        for n in [1, 2, 3]:
            queue.enqueue(n)
        with self.assertRaises(OverflowError):
            queue.enqueue(4)
        self.assertEqual(queue.dequeue(), 1)
        queue.enqueue(4)
        self.assertEqual(queue.head, 1)
        self.assertEqual(queue._state()["tail"], 1)
        self.assertEqual(len(queue), 3)
        self.assertEqual([queue.dequeue() for _ in range(3)], [2, 3, 4])
        with self.assertRaises(IndexError):
            queue.dequeue()

    def test_capacity_one(self):
        queue = am.Queue(capacity=1)
        queue.enqueue(2)
        self.assertEqual(queue.front(), 2)
        self.assertEqual(queue.dequeue(), 2)
        queue.enqueue(3)
        self.assertEqual(queue.dequeue(), 3)

    def test_tree_rejects_cycles_and_multiple_parents(self):
        tree = am.BinaryTree()
        a, b, c = [tree.add_node(n) for n in range(3)]
        tree.link(a, "left", b)
        with self.assertRaises(ValueError):
            tree.link(b, "left", a)
        with self.assertRaises(ValueError):
            tree.link(c, "left", b)
        with self.assertRaises(ValueError):
            tree.link(a, "left", c)
        with self.assertRaises(ValueError):
            tree.link(a, "middle", c)
        self.assertEqual(len(tree._state()["edges"]), 1)

    def test_tree_detach_reconnect_and_delete(self):
        tree = am.BinaryTree()
        a, b, c = [tree.add_node(n) for n in range(3)]
        tree.link(a, "left", b)
        tree.link(b, "right", c)
        tree.unlink(a, "left")
        tree.link(a, "right", b)
        tree.delete_subtree(b)
        self.assertEqual(self.values(tree), [0])
        self.assertEqual(tree._state()["edges"], [])

    def test_graph_direction_duplicate_and_node_cleanup(self):
        graph = am.Graph(directed=True)
        a, b = graph.add_node(1), graph.add_node(2)
        graph.add_edge(a, b)
        graph.add_edge(b, a)
        with self.assertRaises(ValueError):
            graph.add_edge(a, b)
        graph.remove_node(a)
        self.assertEqual(graph._state()["edges"], [])
        with self.assertRaises(KeyError):
            graph.visit(a)

    def test_undirected_reverse_is_duplicate(self):
        graph = am.Graph()
        a, b = graph.add_node(1), graph.add_node(2)
        graph.add_edge(a, b)
        with self.assertRaises(ValueError):
            graph.add_edge(b, a)
        with self.assertRaises(ValueError):
            graph.add_edge(a, a)
        graph.remove_edge(b, a)
        self.assertEqual(graph._state()["edges"], [])

    def test_watch_json_escaping_and_source(self):
        line = sys._getframe().f_lineno + 1
        am.watch("text", '中文 "quote" \\ path\nnext')
        event = self.events()[-1]
        self.assertEqual(event["value"], '中文 "quote" \\ path\nnext')
        self.assertEqual(event["source"]["line"], line)
        self.assertEqual(Path(event["source"]["file"]).name, "test_sdk.py")

    def test_node_and_value_limits(self):
        array = am.SeqList()
        for n in range(128):
            array.append(n)
        with self.assertRaises(OverflowError):
            array.append(129)
        for value in [True, "a", 2 ** 31]:
            with self.assertRaises(ValueError):
                am.SeqList().append(value)

    def test_event_limit(self):
        os.environ["AM_MAX_EVENTS"] = "2"
        am.watch("x", 1)
        am.watch("x", 2)
        with self.assertRaises(RuntimeError):
            am.watch("x", 3)
        self.assertEqual(len(self.events()), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
