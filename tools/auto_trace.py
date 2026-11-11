"""AlgoMotion automatic tracing mode for plain Python code.

Unlike the `algomotion` SDK, this requires no import, no helper container and no
marker: the program is executed unchanged while `sys.settrace` watches line
events, snapshots the live object graph and *infers* structures:

    list[int]                    -> seq_list
    object with .next            -> linked_list
    object with .left/.right     -> tree
    integers                     -> watch variables

The result is written in AlgoMotion protocol v1 (same as the SDK), so the
desktop window, replay model and canvas consume it unchanged.

Usage:  python auto_trace.py <program.py> [<trace.jsonl>]
        The output path defaults to $AM_TRACE_PATH, the same contract the
        algomotion SDK uses, so the desktop runner can swap producers.

Limitations (intentional, documented in README):
  * only structures reachable from the current frame's locals are inferred;
  * list element identity is positional, so an insert animates as a value change;
  * no queue/stack semantics (they look like seq_list);
  * a structure that would violate protocol invariants is skipped with a warning
    instead of corrupting the whole trace.
"""
import json
import os
import sys
import types

MAX_NODES = 128
MAX_STRUCTURES = 16
SKIP_TYPES = (int, float, bool, str, bytes, list, dict, tuple, set, frozenset,
              type, types.ModuleType, types.FunctionType,
              types.BuiltinFunctionType, types.MethodType)


def _is_int(value):
    return type(value) is int and -(2 ** 31) <= value < 2 ** 31


def _valid_tree(state):
    """Mirror the checks ReplayModel performs for type == tree."""
    nodes = {node["id"] for node in state["nodes"]}
    children, slots, degree = set(), set(), {node: 0 for node in nodes}
    for edge in state["edges"]:
        if edge["from"] not in nodes or edge["to"] not in nodes:
            return False
        side = edge["slot"]
        if side not in ("left", "right"):
            return False
        if edge["to"] in children or (edge["from"], side) in slots:
            return False
        children.add(edge["to"])
        slots.add((edge["from"], side))
        degree[edge["to"]] += 1
    ready = [node for node, count in degree.items() if count == 0]
    seen = 0
    while ready:
        current = ready.pop()
        seen += 1
        for edge in state["edges"]:
            if edge["from"] == current:
                degree[edge["to"]] -= 1
                if degree[edge["to"]] == 0:
                    ready.append(edge["to"])
    return seen == len(nodes)


class Tracer:
    def __init__(self, target, out_path):
        self.target = target
        self.stream = open(out_path, "w", encoding="utf-8")
        self.limit = max(1, int(os.environ.get("AM_MAX_EVENTS", "20000")))
        self.seq = 0
        self.node_counter = 0
        self.node_ids = {}
        self.keep_alive = []
        self.structure_ids = {}
        self.structure_names = {}
        self.structure_counter = 0
        self.last_structure = {}
        self.last_watch = {}
        self.pending = {}
        self.warned = set()
        self.truncated = False

    # -- diagnostics ------------------------------------------------------
    def warn(self, key, message):
        if key in self.warned:
            return
        self.warned.add(key)
        sys.stderr.write("auto-trace: %s\n" % message)
        sys.stderr.flush()

    # -- protocol ---------------------------------------------------------
    def emit(self, event):
        if self.seq >= self.limit:
            if not self.truncated:
                self.truncated = True
                self.warn("limit", "event limit %d reached; recording stopped" % self.limit)
            return
        self.seq += 1
        event.update(version=1, seq=self.seq)
        self.stream.write(json.dumps(event, ensure_ascii=False, separators=(",", ":")) + "\n")
        self.stream.flush()

    def structure_id(self, key, value, name):
        sid = self.structure_ids.get(key)
        if sid is None:
            if self.structure_counter >= MAX_STRUCTURES:
                self.warn("structures", "more than %d structures; extra ones are ignored"
                          % MAX_STRUCTURES)
                return None
            self.structure_counter += 1
            sid = "s%d" % self.structure_counter
            self.structure_ids[key] = sid
            self.structure_names[sid] = name
            self.keep_alive.append(value)
        return sid

    def node_id(self, obj):
        key = id(obj)
        if key not in self.node_ids:
            self.node_counter += 1
            self.node_ids[key] = "n%d" % self.node_counter
            self.keep_alive.append(obj)
        return self.node_ids[key]

    # -- inference --------------------------------------------------------
    def is_user_object(self, value):
        if isinstance(value, SKIP_TYPES):
            return False
        return hasattr(value, "__dict__") and type(value).__module__ != "builtins"

    def classify(self, value):
        if type(value) is list:
            if len(value) <= MAX_NODES and all(_is_int(item) for item in value):
                return "seq_list"
            return None
        if self.is_user_object(value):
            if hasattr(value, "left") or hasattr(value, "right"):
                return "tree"
            if hasattr(value, "next"):
                return "linked_list"
        return None

    def node_value(self, obj):
        for attribute in ("value", "val", "data"):
            candidate = getattr(obj, attribute, None)
            if _is_int(candidate):
                return candidate
        return None

    def seq_snapshot(self, name, values, sid):
        capacity, size = 1, len(values)
        while capacity < size:
            capacity *= 2
        return {"id": sid, "name": name, "type": "seq_list",
                "nodes": [{"id": "e%d" % index, "value": item}
                          for index, item in enumerate(values)],
                "edges": [], "size": size, "capacity": capacity}

    def chain_snapshot(self, name, head, sid, type_name):
        nodes, edges, seen = [], [], set()
        current = head
        while current is not None and len(nodes) < MAX_NODES:
            if not self.is_user_object(current) or id(current) in seen:
                break
            seen.add(id(current))
            value = self.node_value(current)
            if value is None:
                break
            node_id = self.node_id(current)
            nodes.append({"id": node_id, "value": value})
            following = getattr(current, "next", None)
            if self.is_user_object(following):
                edges.append({"from": node_id, "to": self.node_id(following), "slot": "next"})
            current = following
        known = {node["id"] for node in nodes}
        edges = [edge for edge in edges if edge["to"] in known]
        return {"id": sid, "name": name, "type": type_name,
                "nodes": nodes, "edges": edges, "size": len(nodes)}

    def tree_snapshot(self, name, root, sid):
        nodes, edges, seen, stack = [], [], set(), [root]
        while stack and len(nodes) < MAX_NODES:
            current = stack.pop()
            if current is None or not self.is_user_object(current) or id(current) in seen:
                continue
            seen.add(id(current))
            value = self.node_value(current)
            if value is None:
                continue
            node_id = self.node_id(current)
            nodes.append({"id": node_id, "value": value})
            for side in ("right", "left"):
                child = getattr(current, side, None)
                if self.is_user_object(child) and self.node_value(child) is not None:
                    edges.append({"from": node_id, "to": self.node_id(child), "slot": side})
                    stack.append(child)
        known = {node["id"] for node in nodes}
        edges = [edge for edge in edges if edge["to"] in known]
        return {"id": sid, "name": name, "type": "tree",
                "nodes": nodes, "edges": edges, "size": len(nodes)}

    def snapshot(self, scope, name, value):
        kind = self.classify(value)
        if kind is None:
            return None
        # Identity is (function name, variable name): a variable keeps its card
        # while it is rebound (e.g. `head = Node(...)`), which is what a reader
        # expects. Function arguments are skipped by the caller, so constructor
        # noise (`self`, `next_node`) never becomes a structure.
        sid = self.structure_id((scope, name, kind), value, name)
        if sid is None:
            return None
        if kind == "seq_list":
            return self.seq_snapshot(name, value, sid)
        if kind == "tree":
            state = self.tree_snapshot(name, value, sid)
            if not _valid_tree(state):
                self.warn("tree:" + sid, "skipped a tree that would violate protocol invariants")
                return None
            return state
        return self.chain_snapshot(name, value, sid, kind)

    # -- publication ------------------------------------------------------
    def collect(self, frame):
        structures, watches = {}, {}
        code = frame.f_code
        arguments = set(code.co_varnames[:code.co_argcount + code.co_kwonlyargcount])
        scope = code.co_name
        for name, value in list(frame.f_locals.items()):
            if not isinstance(name, str) or name.startswith("__") or name in arguments:
                continue
            state = self.snapshot(scope, name, value)
            if state is not None:
                structures[state["id"]] = state
            elif _is_int(value) and 1 <= len(name) <= 80:
                watches[name] = value
            elif 1 <= len(name) <= 80 and (type(value) is bool or
                                           (type(value) is str and len(value) <= 256)):
                watches[name] = value
        return structures, watches

    def publish(self, collected, line):
        structures, watches = collected
        if not 1 <= line:
            return
        for sid, state in structures.items():
            encoded = json.dumps(state, ensure_ascii=False, separators=(",", ":"))
            if self.last_structure.get(sid) != encoded:
                operation = self.operation(state, self.last_structure.get(sid))
                self.last_structure[sid] = encoded
                self.emit({"kind": "structure", "structure": sid, "op": operation,
                           "state": state, "focus": [], "detail": {},
                           "source": {"file": self.target, "line": line}})
        for name, value in watches.items():
            if self.last_watch.get(name) != value:
                self.last_watch[name] = value
                self.emit({"kind": "watch", "name": name, "value": value,
                           "source": {"file": self.target, "line": line}})

    def operation(self, state, previous_json):
        """Infer the operation label from the snapshot difference.

        The protocol lets the GUI show a Chinese verb per step; without the SDK
        we do not know the method that ran, so the size/value delta is the best
        available signal.
        """
        if previous_json is None:
            return "create"
        try:
            previous = json.loads(previous_json)
        except ValueError:
            return "update"
        old = [node["value"] for node in previous.get("nodes", [])]
        new = [node["value"] for node in state["nodes"]]
        if len(new) > len(old):
            return "insert"
        if len(new) < len(old):
            return "erase"
        return "write" if old != new else "update"

    # -- tracing ----------------------------------------------------------
    def trace(self, frame, event, arg):
        if frame.f_code.co_filename != self.target:
            return self.trace if event == "call" else None
        key = id(frame)
        if event == "line":
            previous = self.pending.get(key)
            collected = self.collect(frame)
            if previous is not None:
                self.publish(collected, previous)
            self.pending[key] = frame.f_lineno
        elif event == "return":
            previous = self.pending.pop(key, None)
            if previous is not None:
                self.publish(self.collect(frame), previous)
        return self.trace


def main(source_path, out_path):
    target = os.path.abspath(source_path)
    with open(target, encoding="utf-8") as handle:
        source = handle.read()
    code = compile(source, target, "exec")
    tracer = Tracer(target, out_path)
    namespace = {"__name__": "__main__", "__file__": target}
    import builtins
    namespace["__builtins__"] = builtins
    sys.settrace(tracer.trace)
    try:
        exec(code, namespace)
    finally:
        sys.settrace(None)
        tracer.stream.close()
    return tracer.seq


if __name__ == "__main__":
    arguments = sys.argv[1:]
    if len(arguments) not in (1, 2):
        sys.stderr.write("usage: auto_trace.py <program.py> [<trace.jsonl>]\n")
        raise SystemExit(2)
    source_path = arguments[0]
    out_path = arguments[1] if len(arguments) == 2 else os.environ.get("AM_TRACE_PATH")
    if not out_path:
        sys.stderr.write("auto_trace.py: set AM_TRACE_PATH or pass an output path\n")
        raise SystemExit(2)
    written = main(source_path, out_path)
    # Keep the traced program's stdout clean when the desktop runner owns the
    # process; the summary is only useful for manual command-line runs.
    if not os.environ.get("AM_TRACE_PATH"):
        print("auto-trace: wrote %d events" % written)
