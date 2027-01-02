# `src/output/` — output port

Adapters that render a solved `Plan` on a stream and the text presentation of
the model. A writer never searches: it reads what `Plan` and `PlanStatistics`
expose and formats it. The CLI picks the format with `-o` (text), `-x` (XML) or
`-j` (JSON); `-t` installs the `TreePlanWriter` (the `-t` decomposition tree).

## Contents

| File | Type | Meaning |
|---|---|---|
| `planwriter.hh` | `PlanWriter`, `TextPlanWriter`, `XmlPlanWriter`, `JsonPlanWriter`, `TreePlanWriter`, `createPlanWriter()` | Output port + the three plan adapters, the `-t` tree adapter (implements the core `TreePrinter` port, `core/planner/treeprinter.hh`) and the factory for a format name (`"text"`, `"xml"`, `"json"`). `PlanStatistics` lives in `core/planner/planstatistics.hh` and is included here. |
| `planwriter.cpp` | adapters | Implementations: text reaches `Plan::printPlan`, XML reaches `Plan::toxml`, JSON = plain actions + statistics. |
| `planwriters.hh` | convenience | Includes `planwriter.hh`. |
| `modelwriter.cpp` | task model text | Bodies of the model print hooks (`TaskHeader`, `PrimitiveTask`, `CompoundTask`, `Method`, `TaskNetwork` print/printHead/prettyPrint, `replaceVars`) and `Plan::printPlan`: the HPDL/HDDL text of the model and the `-o`/stdout plan format. The declarations stay in the core (they are part of the `Expression`/`Task` interface); the syntax lives here. Also defines the `prettyprint` presentation metatag (`PRETTYPRINT_TAG`). |
| `treewriter.cpp` | `-t` tree | `TreePlanWriter`, the format of the decomposition tree trace (`Root:`, `Tarea:<n>`, method dump, unifications, `Lista de tareas`, `###`). |
| `xmlwriter.hh/.cpp` | `XmlWriter` | Low-level XML writer: tag open/close, escaping, indentation and a flush; used by `XmlPlanWriter` and by the model's `toxml` methods. |

## Key points

- `PlanStatistics` is the second half of the writer input: primitives, inlines,
  planning ticks, nodes, expansions, inferences, seconds and the real search
  metrics (`iterations`, `generated`, `expanded`, `frontier_peak`, `closed`,
  `pruned`) — extracted from `Plan::getStatistics()` so a writer never touches
  planner internals. The struct itself lives in `core/planner/planstatistics.hh`,
  so `plan.hh` does not include this port header.
- Text and XML adapters delegate to the pre-existing `Plan` print methods, which
  keeps their output byte-identical to the historical binary; JSON is new.
- The model keeps the print hooks (`print`, `printHead`, `printL`, ...) but no
  syntax: the definitions for the task model are in `modelwriter.cpp` (member
  functions of the core classes, so they still reach their private state).
  Print options (`PrintOptions`, `core/common/printoptions.hh`) travel by
  parameter instead of the old `PRINTING_*` globals.
- `createPlanWriter(name)` returns `0` for an unknown name and the caller owns
  the returned writer.
- XML note: `-x` writes the temporal network (`<tcnm>`) only when the domain is
  timed (`stp` is allocated in `Plan::solve` for timed domains only); on a
  non-temporal domain the document is `<plan>` + `<tasks>` + `</plan>`. Until
  this guard, `Plan::toxml` dereferenced the null `stp` and the process died
  with SIGSEGV after writing only the opening `<plan ...>` tag.

## Adding a format

Implement `PlanWriter` in a new adapter in `planwriter.hh/.cpp`, add its name to
`createPlanWriter()`, expose the CLI flag in `main.cpp`, and add a
`salida_*` test in `tests/run_tests.sh` + `CMakeLists.txt`.
