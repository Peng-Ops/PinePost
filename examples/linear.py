import algomotion as am

# Identical values retain distinct node identities.
array = am.SeqList("Array")
links = am.LinkedList("Links")
for value in [12, 24, 24, 48]:
    am.watch("value", value)
    array.append(value)
    links.append(value)

# Compare moving array elements with reconnecting list links.
array.insert(1, 99)
links.insert(1, 99)
array.set(2, 36)
links.set(2, 36)
array.erase(0)
links.erase(0)
result = links.get(1)
am.watch("result", result)
print("Result:", result)
