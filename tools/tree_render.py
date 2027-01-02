#!/usr/bin/env python3
"""Validate the skill tree and generate everything that is derived from it.

    python3 tools/tree_render.py          # validate, then write tree/INDEX.md and tree/graph.md
    python3 tools/tree_render.py --check  # validate only (CI); exit code = number of problems

The YAML files under tree/ are the data. Nothing in tree/INDEX.md or tree/graph.md is edited by hand.
"""
import glob, os, re, sys, collections, yaml

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
TREE = os.path.join(ROOT, "tree")
STATUSES = {"todo", "has code", "in progress", "in review", "done"}

def load():
    lessons, problems = {}, []
    for path in sorted(glob.glob(os.path.join(TREE, "**", "*.yaml"), recursive=True)):
        with open(path, encoding="utf-8") as f:
            d = yaml.safe_load(f)
        rel = os.path.relpath(path, TREE)
        for key in ("id", "title", "track", "requires", "teaches", "sources", "status"):
            if key not in d: problems.append(f"{rel}: missing '{key}'")
        if d.get("id") in lessons: problems.append(f"{rel}: duplicate id {d['id']}")
        if d.get("id") and os.path.basename(path) != d["id"] + ".yaml": problems.append(f"{rel}: file name does not match id {d['id']}")
        if d.get("status") not in STATUSES: problems.append(f"{rel}: status '{d.get('status')}' is not one of {sorted(STATUSES)}")
        if d.get("track") not in ("concepts", "graphics", "cpp"): problems.append(f"{rel}: track '{d.get('track')}' is not concepts, graphics or cpp")
        lessons[d.get("id")] = d
    return lessons, problems

def validate(lessons, problems):
    for id, d in lessons.items():
        for r in d.get("requires", []):
            if r not in lessons: problems.append(f"{id}: requires unknown lesson {r}")
    # cycles, by DFS
    state = {}
    def visit(id, stack):
        state[id] = 1
        for r in lessons[id].get("requires", []):
            if r not in lessons: continue
            if state.get(r) == 1: problems.append(f"cycle: {' -> '.join(stack + [id, r])}")
            elif state.get(r) is None: visit(r, stack + [id])
        state[id] = 2
    for id in lessons: 
        if state.get(id) is None: visit(id, [])
    # "requires lists only direct needs": A must not list C if some B in A.requires already reaches C
    def reach(id, seen):
        for r in lessons[id].get("requires", []):
            if r in lessons and r not in seen: seen.add(r); reach(r, seen)
        return seen
    for id, d in lessons.items():
        reqs = d.get("requires", [])
        for r in reqs:
            if r not in lessons: continue
            for other in reqs:
                if other != r and other in lessons and r in reach(other, set()):
                    problems.append(f"{id}: requires {r} is already implied by {other}; list only direct needs")
    return problems

def check_code(lessons, problems):
    """A lesson marked 'has code' names where: the code must be in that file, and the test must be built and use the file's header."""
    def read(rel):
        path = os.path.join(ROOT, rel)
        if not os.path.isfile(path): return None
        with open(path, encoding="utf-8") as f: return f.read()
    built = read("physics/CMakeLists.txt") or ""
    for id, d in lessons.items():
        code, tests = d.get("code") or [], d.get("tests") or []
        if d.get("status") == "has code" and not (code and tests): problems.append(f"{id}: 'has code' needs both 'code' and 'tests'")
        if d.get("status") == "todo" and (code or tests): problems.append(f"{id}: has code or tests listed, but status is todo")
        try: places = [next(iter(e.items())) for e in code]; checks = [next(iter(e.items())) for e in tests]
        except AttributeError: problems.append(f"{id}: write each entry of code and tests as 'file: name'"); continue
        for rel, name in places:
            text = read(rel)
            if text is None: problems.append(f"{id}: no file {rel}")
            elif str(name) not in text: problems.append(f"{id}: {rel} has no '{name}'")
        names = {re.match(r"(?:struct |class )?(\w+)", str(name)).group(1) for _, name in places}
        for rel, name in checks:
            text = read(rel)
            if text is None: problems.append(f"{id}: no file {rel}"); continue
            if f"TEST_CASE({name})" not in text: problems.append(f"{id}: {rel} has no test '{name}'")
            if os.path.basename(rel) not in built: problems.append(f"{id}: physics/CMakeLists.txt does not build {rel}")
            if names and not any(re.search(rf"\b{n}\b", text) for n in names): problems.append(f"{id}: {rel} never uses {' or '.join(sorted(names))}")
    return problems

def topo(lessons):
    order, seen = [], set()
    def visit(id):
        if id in seen: return
        seen.add(id)
        for r in lessons[id].get("requires", []): 
            if r in lessons: visit(r)
        order.append(id)
    for id in sorted(lessons): visit(id)
    return order

def render(lessons):
    order = topo(lessons)
    by_area = collections.OrderedDict()
    for id in order: by_area.setdefault(id.split(".")[0], []).append(id)
    n_done = sum(1 for d in lessons.values() if d["status"] == "done")
    n_code = sum(1 for d in lessons.values() if d["status"] == "has code")
    n_src = sum(1 for d in lessons.values() if d["sources"])
    lines = ["# Skill tree index", "", "Generated by `tools/tree_render.py` from the YAML files in this folder. Do not edit.", "",
             f"{len(lessons)} lessons: {n_done} done, {n_code} with tested code in the physics library but no finished lesson, {n_src} with original ATLAS repositories, {len(lessons) - n_src} with none (gaps, or taught only in `course/igme309`).", ""]
    for area, ids in by_area.items():
        lines += [f"## {area}", "", "| Lesson | Requires | Teaches | Sources | Code | Status |", "|---|---|---|---|---|---|"]
        for id in ids:
            d = lessons[id]
            src = ", ".join(f"[{s.split('/')[-1]}](https://github.com/{s})" for s in d["sources"]) or "none"
            code = ", ".join(f"[{os.path.basename(f)}](../{f})" for e in d.get("code") or [] for f in e) or "none"
            lines.append(f"| `{id}` {d['title']} | {', '.join(f'`{r}`' for r in d['requires']) or 'start here'} | {'; '.join(d['teaches'])} | {src} | {code} | {d['status']} |")
        lines.append("")
    # work queue: not done, every requirement done
    ready = [id for id in order if lessons[id]["status"] != "done" and all(lessons[r]["status"] == "done" for r in lessons[id]["requires"] if r in lessons)]
    lines += ["## Ready to build", "", "Lessons whose requirements are all done, in dependency order. With nothing done yet, these are the roots.", ""]
    lines += [f"- `{id}` {lessons[id]['title']}" for id in ready] + [""]
    with open(os.path.join(TREE, "INDEX.md"), "w", encoding="utf-8") as f: f.write("\n".join(lines))
    # the picture: one Mermaid graph per area, since the whole tree is too big for one drawing
    g = ["# Skill tree picture", "", "Generated by `tools/tree_render.py`. Do not edit. Arrows point from a lesson to what it requires. Dashed boxes have no original ATLAS repository.", ""]
    for area, ids in by_area.items():
        g += [f"## {area}", "", "```mermaid", "graph LR"]
        idset = set(ids)
        for id in ids:
            d = lessons[id]; node = id.replace(".", "_").replace("-", "_")
            label = d["title"].replace('"', "'")
            g.append(f'  {node}["{label}"]' if d["sources"] else f'  {node}("{label}")')
            if not d["sources"]: g.append(f"  style {node} stroke-dasharray: 4 3")
        for id in ids:
            node = id.replace(".", "_").replace("-", "_")
            for r in lessons[id]["requires"]:
                if r in lessons:
                    rn = r.replace(".", "_").replace("-", "_")
                    if r in idset: g.append(f"  {node} --> {rn}")
                    else: g.append(f'  {node} -.-> {rn}["{lessons[r]["title"]}"]')
        g += ["```", ""]
    with open(os.path.join(TREE, "graph.md"), "w", encoding="utf-8") as f: f.write("\n".join(g))
    return len(ready)

if __name__ == "__main__":
    lessons, problems = load()
    problems = check_code(lessons, validate(lessons, problems))
    for p in problems: print("problem:", p)
    if "--check" in sys.argv:
        print(f"{len(lessons)} lessons, {len(problems)} problems"); sys.exit(len(problems))
    if problems: sys.exit(len(problems))
    n = render(lessons)
    print(f"{len(lessons)} lessons; wrote tree/INDEX.md and tree/graph.md; {n} ready to build")
