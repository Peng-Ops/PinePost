"""Tests for the experimental automatic tracing mode (tools/auto_trace.py).

The tracer must produce AlgoMotion protocol v1 from *plain* Python code: no
`import algomotion`, no markers.  These tests check the protocol invariants that
ReplayModel enforces, plus the structure inference itself.
"""
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TRACER = ROOT / "tools" / "auto_trace.py"
EXAMPLE = ROOT / "examples" / "auto" / "plain.py"
TYPES = {"seq_list", "linked_list", "stack", "queue", "tree", "graph"}


def trace(source_text, *, limit=None, name="program.py"):
    """Run the tracer on `source_text` and return the parsed events."""
    with tempfile.TemporaryDirectory() as directory:
        source = Path(directory) / name
        source.write_text(source_text, encoding="utf-8")
        output = Path(directory) / "trace.jsonl"
        environment = dict(os.environ)
        environment.pop("PYTHONPATH", None)
        if limit is not None:
            environment["AM_MAX_EVENTS"] = str(limit)
        # The traced program must not be able to import the SDK: this is what
        # "no library" means in practice.
        result = subprocess.run([sys.executable, str(TRACER), str(source), str(output)],
                                capture_output=True, text=True, env=environment, timeout=60)
        if result.returncode != 0:
            raise AssertionError("tracer failed: %s\n%s" % (result.stderr, result.stdout))
        if not output.exists():
            return [], result
        return [json.loads(line) for line in output.read_text(encoding="utf-8").splitlines()
                if line.strip()], result


def check_protocol(events):
    """The same invariants ReplayModel::loadBytes enforces."""
    structures = {}
    for index, event in enumerate(events, 1):
        assert event["version"] == 1, "bad version"
        assert event["seq"] == index, "seq must be continuous from 1"
        assert event["kind"] in ("structure", "watch"), "unknown kind"
        assert event["source"]["line"] >= 1, "line must be positive"
        if event["kind"] == "watch":
            assert event["name"] and len(event["name"]) <= 80
            assert isinstance(event["value"], (int, float, bool, str))
            continue
        state = event["state"]
        assert state["id"] == event["structure"]
        assert state["type"] in TYPES
        assert isinstance(state["nodes"], list) and isinstance(state["edges"], list)
        assert len(state["nodes"]) <= 128
        identifiers = [node["id"] for node in state["nodes"]]
        assert len(identifiers) == len(set(identifiers)), "duplicate node identity"
        for node in state["nodes"]:
            assert isinstance(node["value"], int) and not isinstance(node["value"], bool)
        known = set(identifiers)
        for edge in state["edges"]:
            assert edge["from"] in known and edge["to"] in known, "dangling edge"
        if state["type"] == "tree":
            children, slots = set(), set()
            for edge in state["edges"]:
                assert edge["slot"] in ("left", "right"), "bad tree slot"
                assert edge["to"] not in children, "node has two parents"
                assert (edge["from"], edge["slot"]) not in slots, "slot reused"
                children.add(edge["to"])
                slots.add((edge["from"], edge["slot"]))
            children_of = {}
            for edge in state["edges"]:
                children_of.setdefault(edge["from"], []).append(edge["to"])
            seen, stack = set(), [node for node in identifiers if node not in children]
            while stack:
                current = stack.pop()
                if current in seen:
                    continue
                seen.add(current)
                stack.extend(children_of.get(current, []))
            assert seen == known, "tree contains a cycle"
        structures[state["id"]] = state
    return structures


class AutoTraceTest(unittest.TestCase):
    def test_plain_example_infers_structures_without_sdk(self):
        events, _ = trace(EXAMPLE.read_text(encoding="utf-8"))
        self.assertGreater(len(events), 5)
        structures = check_protocol(events)

        final = list(structures.values())
        lists = [state for state in final if state["type"] == "seq_list"]
        chains = [state for state in final if state["type"] == "linked_list"]
        self.assertEqual(len(lists), 1, "expected exactly one inferred array")
        self.assertEqual(len(chains), 1, "expected exactly one inferred linked list")
        self.assertEqual([node["value"] for node in lists[0]["nodes"]], [99, 36, 24, 48, 7])
        self.assertEqual([node["value"] for node in chains[0]["nodes"]], [20, 10])

        watched = {event["name"]: event["value"] for event in events if event["kind"] == "watch"}
        self.assertEqual(watched.get("found"), 20)

    def test_lines_point_at_the_statement_that_caused_the_change(self):
        source = "\n".join([
            "numbers = [1, 2, 3]",
            "numbers.append(4)",
            "numbers.insert(0, 9)",
            "numbers[1] = 8",
            "",
        ])
        events, _ = trace(source)
        check_protocol(events)
        sizes_by_line = {}
        for event in events:
            if event["kind"] == "structure":
                sizes_by_line[event["source"]["line"]] = event["state"]["size"]
        self.assertEqual(sizes_by_line.get(2), 4)
        self.assertEqual(sizes_by_line.get(3), 5)
        self.assertEqual(sizes_by_line.get(4), 5)

    def test_tree_is_inferred_and_valid(self):
        source = "\n".join([
            "class Node:",
            "    def __init__(self, value):",
            "        self.value = value",
            "        self.left = None",
            "        self.right = None",
            "",
            "root = Node(1)",
            "root.left = Node(2)",
            "root.right = Node(3)",
            "",
        ])
        events, _ = trace(source)
        structures = check_protocol(events)
        trees = [state for state in structures.values() if state["type"] == "tree"]
        self.assertTrue(trees, "expected an inferred tree")
        self.assertEqual(trees[-1]["size"], 3)
        self.assertEqual(len(trees[-1]["edges"]), 2)

    def test_invalid_tree_is_skipped_instead_of_corrupting_the_trace(self):
        # A shared child makes it a DAG, not a tree: the protocol rejects it, so
        # the tracer must drop that structure and keep the rest valid.
        source = "\n".join([
            "class Node:",
            "    def __init__(self, value, left=None, right=None):",
            "        self.value = value",
            "        self.left = left",
            "        self.right = right",
            "",
            "shared = Node(9)",
            "root = Node(1, shared, shared)",
            "numbers = [1, 2]",
            "numbers.append(3)",
            "",
        ])
        events, result = trace(source)
        check_protocol(events)
        self.assertIn("violate protocol invariants", result.stderr)
        self.assertTrue(any(event["kind"] == "structure" and event["state"]["type"] == "seq_list"
                            for event in events))

    def test_event_limit_is_respected(self):
        source = "numbers = []\n" + "numbers.append(1)\n" * 20
        events, _ = trace(source, limit=5)
        check_protocol(events)
        self.assertLessEqual(len(events), 5)

    def test_unsupported_containers_are_ignored_not_crashing(self):
        source = "\n".join([
            "text = 'abc'",
            "mixed = [1, 'two']",
            "nested = [[1], [2]]",
            "empty = []",
            "empty.append(5)",
            "",
        ])
        events, _ = trace(source)
        check_protocol(events)
        self.assertTrue(any(event["kind"] == "structure" for event in events),
                        "the supported list should still be traced")


if __name__ == "__main__":
    unittest.main()
