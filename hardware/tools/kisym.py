"""Minimal KiCad 7 symbol-library reader: S-expression parsing, symbol lookup
(following `extends`), and pin extraction."""
import os
import re

KICAD_SYMBOLS = os.environ.get("KICAD7_SYMBOL_DIR", "/usr/share/kicad/symbols")


def tokenize(text):
    return re.findall(r'"(?:[^"\\]|\\.)*"|\(|\)|[^\s()]+', text)


def parse(text):
    stack = [[]]
    for tok in tokenize(text):
        if tok == "(":
            stack.append([])
        elif tok == ")":
            done = stack.pop()
            stack[-1].append(done)
        else:
            stack[-1].append(tok)
    return stack[0]


def unquote(s):
    if isinstance(s, str) and s.startswith('"'):
        return s[1:-1].replace('\\"', '"')
    return s


def quote(s):
    return '"' + str(s).replace('"', '\\"') + '"'


def dump(node, indent=0):
    if not isinstance(node, list):
        return node
    if all(not isinstance(x, list) for x in node):
        return "(" + " ".join(node) + ")"
    pad = "  " * (indent + 1)
    parts = []
    for x in node:
        parts.append(dump(x, indent + 1) if isinstance(x, list) else x)
    head = []
    rest = []
    for x, s in zip(node, parts):
        (rest if isinstance(x, list) or rest else head).append(s)
    return "(" + " ".join(head) + "".join("\n" + pad + s for s in rest) + ")"


_libs = {}


def load_lib(path):
    if path not in _libs:
        with open(path) as f:
            _libs[path] = parse(f.read())[0]
    return _libs[path]


def lib_path(lib):
    if os.path.isabs(lib) or lib.endswith(".kicad_sym"):
        return lib
    return os.path.join(KICAD_SYMBOLS, lib + ".kicad_sym")


def find_symbol(lib, name):
    root = load_lib(lib_path(lib))
    for node in root:
        if isinstance(node, list) and node and node[0] == "symbol" and unquote(node[1]) == name:
            return node
    raise KeyError(f"{name} not in {lib}")


def flatten_symbol(lib, name):
    """Return a self-contained symbol node (resolving `extends`)."""
    sym = find_symbol(lib, name)
    ext = [x for x in sym if isinstance(x, list) and x and x[0] == "extends"]
    if not ext:
        return sym
    base = flatten_symbol(lib, unquote(ext[0][1]))
    base_name = unquote(base[1])
    out = ["symbol", quote(name)]
    props = {unquote(x[1]): x for x in sym if isinstance(x, list) and x and x[0] == "property"}
    for x in base[2:]:
        if isinstance(x, list) and x and x[0] == "property" and unquote(x[1]) in props:
            out.append(props.pop(unquote(x[1])))
        elif isinstance(x, list) and x and x[0] == "symbol":
            sub = list(x)
            sub[1] = quote(unquote(x[1]).replace(base_name, name, 1))
            out.append(sub)
        else:
            out.append(x)
    out.extend(props.values())
    return out


def pins(sym):
    """[(number, name, x, y, angle, type)] for every pin, in symbol units (mm, y up)."""
    result = []

    def walk(node):
        for x in node:
            if isinstance(x, list) and x:
                if x[0] == "pin":
                    at = next(a for a in x if isinstance(a, list) and a[0] == "at")
                    name = next(a for a in x if isinstance(a, list) and a[0] == "name")
                    num = next(a for a in x if isinstance(a, list) and a[0] == "number")
                    length = next(a for a in x if isinstance(a, list) and a[0] == "length")
                    result.append(dict(num=unquote(num[1]), name=unquote(name[1]),
                                       x=float(at[1]), y=float(at[2]),
                                       angle=float(at[3]) if len(at) > 3 else 0.0,
                                       type=x[1], length=float(length[1])))
                elif x[0] == "symbol":
                    walk(x)
    walk(sym)
    return result


def prop(sym, key):
    for x in sym:
        if isinstance(x, list) and x and x[0] == "property" and unquote(x[1]) == key:
            return unquote(x[2])
    return None


if __name__ == "__main__":
    import sys
    lib, name = sys.argv[1], sys.argv[2]
    s = flatten_symbol(lib, name)
    print(name, "footprint:", prop(s, "Footprint"))
    for p in sorted(pins(s), key=lambda p: (len(p["num"]), p["num"])):
        print(f'  {p["num"]:>4} {p["name"]:<18} {p["type"]}')
