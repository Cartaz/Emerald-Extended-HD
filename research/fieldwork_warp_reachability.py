"""ROM-free diagnostic for warp approach connectivity; never proves a warp.

A static tile being passable does not mean a player can reach it. This
module classifies candidate approaches relative to an OBSERVED start tile
and optionally observed blocked directed edges. No game state is mutated.
"""
from collections import deque


def classify_approaches(width, height, free, start, approaches, blocked=()):
    """Return counts and candidate indices reachable by static BFS.

    Directions use the autopilot convention: 0=N, 1=S, 2=W, 3=E.
    blocked contains (x, y, direction) observations. Results remain
    hypotheses until actual joypad traversal and map-ID verification.
    """
    if not (1 <= width <= 160 and 1 <= height <= 160):
        raise ValueError("Invalid geometry")
    if len(free) != width * height:
        raise ValueError("Invalid walkability array")
    sx, sy = start
    if not (0 <= sx < width and 0 <= sy < height):
        raise ValueError("Start outside layout")
    if not free[sy * width + sx]:
        raise ValueError("Start is statically impassable")
    blocked = set(blocked)
    directions = ((0, -1), (0, 1), (-1, 0), (1, 0))
    for x, y, d in blocked:
        if not (0 <= x < width and 0 <= y < height and 0 <= d < 4):
            raise ValueError("Invalid observed blocked edge")
    seen = {(sx, sy)}
    queue = deque([(sx, sy)])
    while queue:
        x, y = queue.popleft()
        for d, (dx, dy) in enumerate(directions):
            nx, ny = x + dx, y + dy
            if ((x, y, d) in blocked or not (0 <= nx < width and 0 <= ny < height)
                    or not free[ny * width + nx] or (nx, ny) in seen):
                continue
            seen.add((nx, ny))
            queue.append((nx, ny))
    reachable = []
    for i, candidate in enumerate(approaches):
        ax, ay, direction = candidate
        if not (0 <= ax < width and 0 <= ay < height and 1 <= direction <= 4):
            raise ValueError("Invalid warp approach")
        # ROM direction values match MapConnections: 1=S, 2=N, 3=W, 4=E.
        # The low-level controller uses 0=N, 1=S, 2=W, 3=E.
        joypad_direction = {1: 1, 2: 0, 3: 2, 4: 3}[direction]
        if (ax, ay) in seen and (ax, ay, joypad_direction) not in blocked:
            # Candidate direction 1=N, 2=S, 3=W, 4=E.
            reachable.append(i)
    return {
        "static_candidates": len(approaches),
        "reachable_approach_indices": reachable,
        "reachable_approaches": len(reachable),
        "status": "STATIC_BFS_ONLY_NOT_A_VERIFIED_WARP",
    }
