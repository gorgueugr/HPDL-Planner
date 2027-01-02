# `src/core/planner/search/` — search ports

The seam between `Plan` and the search algorithm. `Plan::solve()` initialises
the model, state and temporal network and then hands the whole search to the
configured `SearchStrategy`; the algorithm decides which context to expand,
when to backtrack and when the search is over. `Plan` exposes only the few
internals an adapter needs through `PlanSearchAccess`.

## Contents

Each search algorithm lives in its own folder (`dfs/`, `bfs/`, `ids/`); the
shared ports, registries and helpers stay at the root of `search/`.

| File | Type | Meaning |
|---|---|---|
| `searchstrategy.hh/.cpp` | `SearchStrategy`, `SearchStrategies` | Algorithm port (`name()`, `search(Plan*)`) and its registry/factory by name (`create`, `names`). |
| `dfs/dfssearch.hh/.cpp` | `DepthFirstSearch` | Default adapter (`"dfs"`): the historical `Plan::mainLoop()` loop, moved verbatim. |
| `dfs/dfspass.hh/.cpp` | `runDepthFirstPass` | Shared depth-first pass of the historical loop; reports solution, exhausted tree, cut by `FLAG_DEPTH_LIMIT` or stopped by a limit. |
| `bfs/bfssearch.hh/.cpp` | `BreadthFirstSearch` | Breadth-first adapter (`"bfs"`): FIFO frontier of replay paths from the root, returns the shallowest plan. |
| `ids/idssearch.hh/.cpp` | `IterativeDeepeningSearch` | Iterative deepening adapter (`"ids"`): depth-first passes with a growing depth bound (restarting between passes), returns the shallowest plan with DFS memory. |
| `agendaprep.hh/.cpp` | `prepareAgenda` | Agenda post-processing shared by the strategies (duplicates, `:inmediate`, join points). |
| `frontier.hh/.cpp` | `Frontier`, `LifoFrontier`, `FifoFrontier`, `Frontiers` | Open-list port (`push`/`pop`/`empty`/`size`) with LIFO and FIFO adapters and a registry. |
| `heuristic.hh/.cpp` | `Heuristic`, `ZeroHeuristic`, `Heuristics` | Node-evaluation port (`evaluate(plan, context)`, 0 = no guidance); default `"zero"`. |
| `searchconfig.hh` | `SearchConfig` | Value object: strategy/frontier/heuristic names plus limits and flags (defaults `dfs`/`lifo`/`zero`, no limits). |
| `planaccess.hh/.cpp` | `PlanSearchAccess` | The only `friend` of `Plan`: narrow accessors to `stack`, `stack_copy`, `tasknetwork`, `domain`, `stp`, `plan`, `expand`, `nodeCounter`, `startTime`, plus `restart` (rewind to the initial state). |

## Rules

- `SearchStrategy` is the algorithm; `Selector` (`core/planner/selector.hh`) is
  the branching policy inside a context — do not conflate them.
- `Plan` **owns** the injected strategy/frontier/heuristic (setter deletes the
  previous, destructor frees, `0` releases). `setSelector` is non-owning.
- DFS still uses `Plan::stack` as its open list (it is also the context chain
  read by `getContext()`/`getCurrentAgenda()` and the tree copy), so
  `LifoFrontier` is detached: a new algorithm that wants a real open list is
  where migrating off `Plan::stack` gets decided.
- BFS cannot keep sibling contexts alive (the state is a single mutable chain
  with undo deltas), so its FIFO frontier holds replay paths (the child index
  chosen at each depth) and `BreadthFirstSearch` reaches each queued context
  with `PlanSearchAccess::restart()` + replay. It normalizes contexts with
  `prepareAgenda` (the same block as DFS), honours the same limits, and the
  counters accumulate across replays.
- IDS reuses the shared depth-first pass (`dfspass`) with `FLAG_DEPTH_LIMIT`
  set to 1, 2, 3, ... and restarts the plan between passes. A pass that
  exhausts the tree without any context cut by the bound stops the iteration
  (no plan); a caller-supplied `FLAG_DEPTH_LIMIT` caps the bound.
- CLI: `--search <name>` (default `dfs`; `--search list` lists names; unknown
  names are rejected listing the available ones). Registered algorithms:
  `dfs` (default), `bfs` and `ids`.

## Adding an algorithm

1. Create a folder for it (e.g. `greedy/`) with `mysearch.hh/.cpp` implementing
   `SearchStrategy`.
2. Register it in `SearchStrategies::create()` (and add its name to
   `names()`) in `searchstrategy.cpp`.
3. Use `PlanSearchAccess` for anything beyond the public `Plan` API; use the
   `Frontier`/`Heuristic` ports if the algorithm needs them, and
   `prepareAgenda` to normalize every generated context.
4. Add a test to `tests/run_tests.sh` + `CMakeLists.txt`.
