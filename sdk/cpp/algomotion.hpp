#pragma once
// AlgoMotion C++17 tracing SDK. Uses only the standard library.
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace am {
namespace detail {
inline std::string quote(const std::string& text) {
    std::string out = "\"";
    const char* hex = "0123456789abcdef";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += char(c); }
        else if (c < 32) { out += "\\u00"; out += hex[c >> 4]; out += hex[c & 15]; }
        else out += char(c);
    }
    return out + '"';
}
inline std::string object(std::initializer_list<std::pair<std::string, std::string>> fields) {
    std::string out = "{";
    for (const auto& field : fields) {
        if (out.size() > 1) out += ',';
        out += quote(field.first) + ':' + field.second;
    }
    return out + '}';
}
inline std::string array(const std::vector<std::string>& items) {
    std::string out = "[";
    for (const auto& item : items) { if (out.size() > 1) out += ','; out += item; }
    return out + ']';
}
inline std::string ids(const std::vector<std::string>& items) {
    std::vector<std::string> out;
    for (const auto& item : items) out.push_back(quote(item));
    return array(out);
}
struct Source { std::string file; int line = 0; };
inline thread_local Source source;
struct SourceGuard {
    Source previous;
    SourceGuard(const char* file, int line) : previous(source) { source = {file, line}; }
    ~SourceGuard() { source = previous; }
};
struct Recorder {
    std::ofstream stream;
    int seq = 0, structures = 0, limit = 20000;
    Recorder() {
        const char* path = std::getenv("AM_TRACE_PATH");
        stream.open(path ? path : "algomotion.jsonl", std::ios::binary | std::ios::trunc);
        if (!stream) throw std::runtime_error("cannot open AlgoMotion trace file");
        if (const char* cap = std::getenv("AM_MAX_EVENTS")) limit = std::stoi(cap);
    }
    void emit(std::string event) {
        if (seq >= limit) throw std::runtime_error("AlgoMotion event limit reached");
        event.pop_back();
        event += ",\"version\":1,\"seq\":" + std::to_string(++seq);
        event += ",\"source\":" + object({{"file", quote(source.file)},
                                           {"line", std::to_string(source.line)}}) + "}\n";
        stream << event;
        stream.flush();
        if (!stream) throw std::runtime_error("cannot write AlgoMotion trace file");
    }
};
inline Recorder& recorder() { static Recorder instance; return instance; }
struct Node { std::string id; int value; int slot = -1; };
struct Edge { std::string from, to, slot; };
inline std::string nodes_json(const std::vector<Node>& nodes) {
    std::vector<std::string> values;
    for (const auto& node : nodes) {
        if (node.slot < 0) values.push_back(object({{"id", quote(node.id)},
                                                  {"value", std::to_string(node.value)}}));
        else values.push_back(object({{"id", quote(node.id)}, {"value", std::to_string(node.value)},
                                      {"slot", std::to_string(node.slot)}}));
    }
    return array(values);
}
inline std::string edges_json(const std::vector<Edge>& edges) {
    std::vector<std::string> values;
    for (const auto& edge : edges)
        values.push_back(object({{"from", quote(edge.from)}, {"to", quote(edge.to)},
                                 {"slot", quote(edge.slot)}}));
    return array(values);
}
} // namespace detail

class Structure {
protected:
    std::string id_, name_, type_;
    int serial_ = 0;
    explicit Structure(std::string name, std::string type) : name_(std::move(name)), type_(std::move(type)) {
        if (name_.empty() || name_.size() > 80) throw std::invalid_argument("invalid structure name");
        auto& rec = detail::recorder();
        if (++rec.structures > 16) throw std::length_error("at most 16 structures per execution");
        id_ = "s" + std::to_string(rec.structures);
    }
    detail::Node node(int value) { return {"n" + std::to_string(++serial_), value}; }
    virtual std::string state() const = 0;
    void emit(const std::string& op, const std::vector<std::string>& focus = {},
              const std::string& info = "{}") const {
        detail::recorder().emit(detail::object({{"kind", detail::quote("structure")},
            {"op", detail::quote(op)}, {"structure", detail::quote(id_)}, {"state", state()},
            {"focus", detail::ids(focus)}, {"detail", info}}));
    }
public:
    virtual ~Structure() = default;
    Structure(const Structure&) = delete;
    Structure& operator=(const Structure&) = delete;
};

class SeqList : public Structure {
protected:
    std::vector<detail::Node> data_;
    int capacity_ = 1;
    SeqList(std::string name, std::string type) : Structure(std::move(name), std::move(type)) {}
    void check(int index, bool insert = false) const {
        if (index < 0 || index >= size() + int(insert)) throw std::out_of_range("index out of range (zero-based)");
    }
    virtual std::vector<detail::Edge> edges() const { return {}; }
    std::string state() const override {
        return detail::object({{"id", detail::quote(id_)}, {"name", detail::quote(name_)},
            {"type", detail::quote(type_)}, {"nodes", detail::nodes_json(data_)},
            {"edges", detail::edges_json(edges())}, {"capacity", std::to_string(capacity_)},
            {"size", std::to_string(size())}});
    }
public:
    explicit SeqList(std::string name = "list") : SeqList(std::move(name), "seq_list") { emit("create"); }
    int size() const { return int(data_.size()); }
    virtual void insert(int index, int value) {
        check(index, true);
        if (size() >= 128) throw std::length_error("structure node limit reached");
        auto added = node(value);
        int moved = size() - index, old_capacity = capacity_;
        data_.insert(data_.begin() + index, added);
        if (size() > capacity_) capacity_ = std::min(128, capacity_ * 2);
        emit("insert", {added.id}, detail::object({{"index", std::to_string(index)},
            {"moved", std::to_string(moved)}, {"old_capacity", std::to_string(old_capacity)}}));
    }
    void append(int value) { insert(size(), value); }
    virtual int erase(int index) {
        check(index);
        auto removed = data_[index];
        data_.erase(data_.begin() + index);
        emit("erase", {removed.id}, detail::object({{"index", std::to_string(index)},
                                                   {"moved", std::to_string(size() - index)}}));
        return removed.value;
    }
    int get(int index) const {
        check(index);
        emit("read", {data_[index].id}, detail::object({{"index", std::to_string(index)}}));
        return data_[index].value;
    }
    void set(int index, int value) {
        check(index); data_[index].value = value;
        emit("write", {data_[index].id}, detail::object({{"index", std::to_string(index)}}));
    }
};

class LinkedList : public Structure {
    struct Link { detail::Node data; std::unique_ptr<Link> next; };
    std::unique_ptr<Link> head_;
    int size_ = 0;
    void check(int index, bool insert = false) const {
        if (index < 0 || index >= size_ + int(insert)) throw std::out_of_range("index out of range (zero-based)");
    }
    Link* at(int index) const {
        Link* current = head_.get();
        while (index--) current = current->next.get();
        return current;
    }
    std::string state() const override {
        std::vector<detail::Node> nodes;
        std::vector<detail::Edge> edges;
        for (auto* current = head_.get(); current; current = current->next.get()) {
            nodes.push_back(current->data);
            if (current->next) edges.push_back({current->data.id, current->next->data.id, "next"});
        }
        return detail::object({{"id", detail::quote(id_)}, {"name", detail::quote(name_)},
            {"type", detail::quote(type_)}, {"nodes", detail::nodes_json(nodes)},
            {"edges", detail::edges_json(edges)}, {"size", std::to_string(size_)}});
    }
public:
    explicit LinkedList(std::string name = "links") : Structure(std::move(name), "linked_list") { emit("create"); }
    int size() const { return size_; }
    void insert(int index, int value) {
        check(index, true);
        if (size() >= 128) throw std::length_error("structure node limit reached");
        auto added = node(value);
        auto* slot = index == 0 ? &head_ : &at(index - 1)->next;
        auto link = std::make_unique<Link>();
        link->data = added; link->next = std::move(*slot); *slot = std::move(link); ++size_;
        emit("insert", {added.id}, detail::object({{"index", std::to_string(index)},
            {"traversed", std::to_string(index)}, {"moved", "0"}}));
    }
    void append(int value) { insert(size(), value); }
    int erase(int index) {
        check(index);
        auto* slot = index == 0 ? &head_ : &at(index - 1)->next;
        auto removed = std::move(*slot); *slot = std::move(removed->next); --size_;
        emit("erase", {removed->data.id}, detail::object({{"index", std::to_string(index)},
            {"traversed", std::to_string(index)}, {"moved", "0"}}));
        return removed->data.value;
    }
    int get(int index) const {
        check(index); auto* item = at(index);
        emit("read", {item->data.id}, detail::object({{"index", std::to_string(index)}}));
        return item->data.value;
    }
    void set(int index, int value) {
        check(index); auto* item = at(index); item->data.value = value;
        emit("write", {item->data.id}, detail::object({{"index", std::to_string(index)}}));
    }
};

class Stack : private SeqList {
public:
    explicit Stack(std::string name = "stack") : SeqList(std::move(name), "stack") {
        capacity_ = 128; emit("create");
    }
    using SeqList::size;
    void push(int value) {
        if (size() >= 128) throw std::length_error("structure node limit reached");
        auto added = node(value); data_.push_back(added); emit("push", {added.id});
    }
    int pop() {
        if (!size()) throw std::out_of_range("stack is empty");
        auto removed = data_.back(); data_.pop_back(); emit("pop", {removed.id}); return removed.value;
    }
    int top() const {
        if (!size()) throw std::out_of_range("stack is empty");
        emit("read", {data_.back().id}); return data_.back().value;
    }
};

class Queue : public Structure {
    int capacity_, head_ = 0, size_ = 0;
    std::vector<detail::Node> slots_;
    std::string state() const override {
        std::vector<detail::Node> nodes;
        for (int i = 0; i < capacity_; ++i) if (!slots_[i].id.empty()) {
            auto value = slots_[i]; value.slot = i; nodes.push_back(value);
        }
        return detail::object({{"id", detail::quote(id_)}, {"name", detail::quote(name_)},
            {"type", detail::quote(type_)}, {"nodes", detail::nodes_json(nodes)}, {"edges", "[]"},
            {"capacity", std::to_string(capacity_)}, {"head", std::to_string(head_)},
            {"tail", std::to_string((head_ + size_) % capacity_)}, {"size", std::to_string(size_)}});
    }
public:
    explicit Queue(std::string name = "queue", int capacity = 8)
        : Structure(std::move(name), "queue"), capacity_(capacity) {
        if (capacity < 1 || capacity > 128) throw std::invalid_argument("queue capacity must be 1..128");
        slots_.resize(capacity); emit("create");
    }
    int size() const { return size_; }
    void enqueue(int value) {
        if (size_ == capacity_) throw std::overflow_error("queue is full");
        int slot = (head_ + size_) % capacity_;
        slots_[slot] = node(value); ++size_;
        emit("enqueue", {slots_[slot].id}, detail::object({{"slot", std::to_string(slot)}}));
    }
    int dequeue() {
        if (!size_) throw std::out_of_range("queue is empty");
        auto removed = slots_[head_]; slots_[head_] = {};
        head_ = (head_ + 1) % capacity_; --size_; emit("dequeue", {removed.id}); return removed.value;
    }
    int front() const {
        if (!size_) throw std::out_of_range("queue is empty");
        emit("read", {slots_[head_].id}); return slots_[head_].value;
    }
};

class Graph : public Structure {
protected:
    std::vector<detail::Node> nodes_;
    std::vector<detail::Edge> edges_;
    bool directed_;
    Graph(std::string name, std::string type, bool directed)
        : Structure(std::move(name), std::move(type)), directed_(directed) {}
    void check(const std::string& id) const {
        if (std::none_of(nodes_.begin(), nodes_.end(), [&](const auto& n) { return n.id == id; }))
            throw std::out_of_range("unknown node: " + id);
    }
    std::string state() const override {
        return detail::object({{"id", detail::quote(id_)}, {"name", detail::quote(name_)},
            {"type", detail::quote(type_)}, {"nodes", detail::nodes_json(nodes_)},
            {"edges", detail::edges_json(edges_)}, {"directed", directed_ ? "true" : "false"},
            {"size", std::to_string(nodes_.size())}});
    }
    bool matches(const detail::Edge& e, const std::string& a, const std::string& b) const {
        return (e.from == a && e.to == b) || (!directed_ && e.from == b && e.to == a);
    }
public:
    explicit Graph(std::string name = "graph", bool directed = false)
        : Graph(std::move(name), "graph", directed) { emit("create"); }
    std::string add_node(int value) {
        if (nodes_.size() >= 128) throw std::length_error("structure node limit reached");
        auto added = node(value); nodes_.push_back(added); emit("add_node", {added.id}); return added.id;
    }
    void add_edge(const std::string& a, const std::string& b) {
        check(a); check(b);
        if (a == b) throw std::invalid_argument("simple graphs do not support self-loops");
        for (const auto& e : edges_) if (matches(e, a, b)) throw std::invalid_argument("duplicate edge");
        edges_.push_back({a, b, ""}); emit("add_edge", {a, b});
    }
    void remove_edge(const std::string& a, const std::string& b) {
        check(a); check(b);
        auto it = std::find_if(edges_.begin(), edges_.end(), [&](const auto& e) { return matches(e, a, b); });
        if (it == edges_.end()) throw std::invalid_argument("edge does not exist");
        edges_.erase(it); emit("remove_edge", {a, b});
    }
    void remove_node(const std::string& id) {
        check(id);
        edges_.erase(std::remove_if(edges_.begin(), edges_.end(), [&](const auto& e) {
            return e.from == id || e.to == id;
        }), edges_.end());
        nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const auto& n) {
            return n.id == id;
        }), nodes_.end());
        emit("remove_node", {id});
    }
    void visit(const std::string& id) const { check(id); emit("visit", {id}); }
    void set(const std::string& id, int value) {
        check(id);
        for (auto& n : nodes_) if (n.id == id) n.value = value;
        emit("write", {id});
    }
};

class BinaryTree : private Graph {
public:
    explicit BinaryTree(std::string name = "tree") : Graph(std::move(name), "tree", true) { emit("create"); }
    using Graph::add_node;
    using Graph::set;
    using Graph::visit;
    void link(const std::string& parent, const std::string& side, const std::string& child) {
        check(parent); check(child);
        if (side != "left" && side != "right") throw std::invalid_argument("side must be left or right");
        for (const auto& e : edges_) {
            if (e.to == child) throw std::invalid_argument("child already has a parent");
            if (e.from == parent && e.slot == side) throw std::invalid_argument("child slot occupied; unlink first");
        }
        std::vector<std::string> descendants{child};
        for (std::size_t i = 0; i < descendants.size(); ++i)
            for (const auto& e : edges_) if (e.from == descendants[i]) descendants.push_back(e.to);
        if (std::find(descendants.begin(), descendants.end(), parent) != descendants.end())
            throw std::invalid_argument("link would create a cycle");
        edges_.push_back({parent, child, side}); emit("link", {parent, child}, detail::object({{"side", detail::quote(side)}}));
    }
    void unlink(const std::string& parent, const std::string& side) {
        check(parent);
        auto it = std::find_if(edges_.begin(), edges_.end(), [&](const auto& e) {
            return e.from == parent && e.slot == side;
        });
        if (it == edges_.end()) throw std::invalid_argument("child slot is empty");
        auto child = it->to; edges_.erase(it); emit("unlink", {parent, child}, detail::object({{"side", detail::quote(side)}}));
    }
    void delete_subtree(const std::string& root) {
        check(root);
        std::vector<std::string> deleted{root};
        for (std::size_t i = 0; i < deleted.size(); ++i)
            for (const auto& e : edges_) if (e.from == deleted[i]) deleted.push_back(e.to);
        auto contains = [&](const auto& id) { return std::find(deleted.begin(), deleted.end(), id) != deleted.end(); };
        edges_.erase(std::remove_if(edges_.begin(), edges_.end(), [&](const auto& e) {
            return contains(e.from) || contains(e.to);
        }), edges_.end());
        nodes_.erase(std::remove_if(nodes_.begin(), nodes_.end(), [&](const auto& n) {
            return contains(n.id);
        }), nodes_.end());
        std::sort(deleted.begin(), deleted.end()); emit("delete_subtree", deleted);
    }
};

inline void watch_json(const std::string& name, const std::string& json) {
    if (name.empty() || name.size() > 80) throw std::invalid_argument("invalid watch name");
    detail::recorder().emit(detail::object({{"kind", detail::quote("watch")},
        {"name", detail::quote(name)}, {"value", json}}));
}
inline void watch(const std::string& name, int value) { watch_json(name, std::to_string(value)); }
inline void watch(const std::string& name, bool value) { watch_json(name, value ? "true" : "false"); }
inline void watch(const std::string& name, const std::string& value) {
    if (value.size() > 256) throw std::invalid_argument("watch string too long");
    watch_json(name, detail::quote(value));
}
inline void watch(const std::string& name, const char* value) { watch(name, std::string(value)); }
} // namespace am

// A lambda scope preserves return values and evaluates the expression once.
#define AM_STEP(...) ([&]() -> decltype(auto) { \
    ::am::detail::SourceGuard am_source_guard_(__FILE__, __LINE__); \
    return (__VA_ARGS__); }())
#define AM_WATCH(value) AM_STEP(::am::watch(#value, value))
