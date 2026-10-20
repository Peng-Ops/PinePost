import algomotion as am

tree = am.BinaryTree("Tree")
root = tree.add_node(40)
left = tree.add_node(20)
right = tree.add_node(60)
leaf = tree.add_node(10)
tree.link(root, "left", left)
tree.link(root, "right", right)
tree.link(left, "left", leaf)
for node in [leaf, left, root, right]:
    tree.visit(node)
tree.set(right, 70)
tree.unlink(root, "left")
tree.link(right, "left", left)
tree.delete_subtree(left)
print("Moved and deleted a subtree")
