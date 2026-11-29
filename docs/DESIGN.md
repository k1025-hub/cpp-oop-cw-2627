# Design and debugging record

## Namespace and class responsibilities

The core and its callers have a one-way dependency flow:

```text
executable entry points / ROS adapters -> dispatch -> warehouse
                                                  -> audit
local input callers -> app input helpers
```

- `warehouse` contains `Order`, `PickStation`, and `Inventory`. `Inventory`
  owns all mutable station state, validates every state-changing operation,
  returns candidates in station-ID order, and performs reserve/finish
  transitions atomically. It knows neither policies nor ROS 2.
- `dispatch` contains `DispatchPolicy`, its priority and stock implementations,
  and `Scheduler`. The scheduler validates an order, obtains candidates, asks
  the policy to choose one, then asks `Inventory` to reserve it. It is also the
  component that appends dispatch/completion workflow events. `Trace::append`
  remains public so callers can also use `Trace` as a plain event container.
- `audit` contains `Trace`, an insertion-ordered event container. It does not
  validate an order or alter inventory.
- `app` contains input helpers and executable-facing formatting. In
  particular, `normalize_sku` trims surrounding whitespace and converts the
  remaining SKU to uppercase, while ID helpers reject empty or
  surrounding-whitespace IDs.

The input helpers do not depend on the scheduler; domain validation is kept
inside the core too, so callers cannot bypass it by omitting input cleaning.

This separation lets `core_demo`, the tests, and the ROS dispatcher use the
same core implementations. The local build links the target `aim_oop_core`;
the supplied ROS CMake file builds the same five `.cpp` files into a target
named `warehouse_core` and links its nodes to that target. This documents
source reuse, not a claim that the ROS template links a target with the local
name. Neither CMake file has been changed. Public core declarations remain
in `include/` and non-inline implementations remain in the corresponding
`src/` files. The independent Q4 controller retains the template's `debug`
namespace and class layout; ROS adapters retain `warehouse_dispatch`.

## Strategy choice

`priority` selects the first candidate, which is the lexicographically smallest
station ID because `Inventory::available_for` returns sorted candidates.
`stock` selects the candidate with the largest remaining stock and resolves a
stock tie by the lexicographically smaller ID.

For example, with idle stations `S1` (stock 3) and `S2` (stock 5), and order
`O9` requesting one item, both are candidates. `priority` selects `S1`, while
`stock` selects `S2`. Neither policy changes stock or robot state; the
scheduler performs the only reservation after selection.

Concretely, the example order is `Order{"O9", "SKU-A", 1}`. With an additional
idle `S3` holding stock 5, `stock` still selects `S2` because `S2 < S3` in
lexicographic order. A successful `priority` dispatch leaves `S1=2, busy`;
a successful `stock` dispatch from the same initial snapshot leaves
`S2=4, busy`. These are alternative runs from the same starting state.

## State transitions

| Operation | Stock | Robot state | Current order | Trace |
| --- | --- | --- | --- | --- |
| Successful dispatch | Selected station decreases by the positive quantity | Selected station `idle` -> `busy` | Set to the dispatched order ID | Append `DISPATCH <order> <station>` |
| Successful completion | Unchanged; picked stock is not restored | Matching station `busy` -> `idle` | Cleared | Append `COMPLETE <order> <station>` |
| Failed dispatch | Unchanged at every station | Unchanged | Unchanged | No event |
| Repeated/wrong completion | Unchanged | Unchanged | Unchanged | No event |

Before changing a station, `reserve` checks a valid positive order, a valid
station ID, station existence, idle state, and sufficient stock. `finish`
checks the exact station/order pairing and busy state before clearing it. Thus
every failed path is side-effect free and no stock can become negative.

## Q4 debugging evidence

The reproduction begins with `S1=3` and `S2=5`, both idle:

```text
submit O1 2       -> accepted at S1 (S1 stock becomes 1)
submit O2 6       -> must be rejected (only idle S2 has stock 5)
complete S1
submit O3 1       -> accepted at S1 (S1 stock becomes 0)
```

Before the fix, `LegacyDispatcher::submit` subtracted `quantity` from the
first idle station before checking whether the remaining stock was negative.
Therefore the rejected `O2` call changed `S2` from 5 to -1 and produced the
recorded output `S1 no -1 yes 0`.

That initial output is recorded here from the coursework baseline. No
separate before-fix commit was created during this work. It is not presented
as output from the currently fixed executable.

The relevant old sequence was:

```cpp
item.second -= quantity;
if (item.second < 0) {
    return {false, "", "insufficient stock"};
}
```

The fixed method first rejects `quantity <= 0`, then checks the first idle
station before any successful-path writes:

```cpp
if (item.second < quantity) {
    return {false, "", "insufficient stock"};
}
item.second -= quantity;
busy_[station_id] = true;
orders_[station_id] = order_id;
```

The repaired method first rejects non-positive quantities and checks
`stock < quantity`. Only after every check succeeds does it subtract stock,
mark the station busy, and save the order ID. The same reproduction now prints
`S1 no 5 yes 0`. The first-idle-station control flow is intentionally
preserved: an insufficient first idle station is rejected immediately rather
than scanning a later station.

## Boundary verification record

| Case | Input | Expected result | Actual result |
| --- | --- | --- | --- |
| Insufficient stock | `S2` idle with stock 5; submit `O2`, quantity 6 | Reject; `S2` remains stock 5 and idle | Rejected; debug output retains `S2` stock 5 (`S1 no 5 yes 0`) |
| Exact stock | Idle station with stock 1; submit order quantity 1 | Accept; station becomes busy and stock becomes 0 | The final `O3` step is accepted and final `S1` stock is 0 |
| Busy station skipped | `S1` busy for `O1`, `S2` idle with stock 1; submit `O2`, quantity 1 | Accept at `S2`; `S1` is unchanged | `public_tests` accepts `O2` at `S2` and retains `S1`'s busy state |
| Q4 busy station skipped | `LegacyDispatcher`: initial `S1=3`, `S2=5`; submit `O1`, quantity 3, then `O2`, quantity 5 | First order uses `S1`; second skips busy `S1` and uses `S2` | Supplemental boundary test accepted both orders at the expected stations; both stocks became 0 |
| Invalid quantities | Submit quantities 0, -1, and `INT_MIN` to idle stations, through both the core and Q4 controller | Reject without changing stock, robot state, current order, or core trace | All rejected; inventory snapshots and trace remained unchanged in the core; Q4 stock and busy flags remained unchanged |
| Wrong and repeated completion | Core: dispatch `O1` to `S1` and `O2` to `S2`; try completing `O2` at `S1`, then complete `O1` at `S1` twice | Wrong pairing and repeated completion fail without state or trace changes; the first correct completion succeeds | Correct completion alone appended a trace event; all failed attempts preserved inventory snapshots |
| Q4 first-idle control flow | `LegacyDispatcher`: idle `S1=1`, `S2=5`; submit `O1`, quantity 2 | Reject immediately at `S1`, without trying `S2` | Rejected; both stations retained their original stock and idle state; a subsequent quantity-1 order succeeded at `S1` |
| Integer limit | Core: idle `S1=INT_MAX`; submit quantity `INT_MAX`, then complete the order | Accept with stock 0; completion keeps stock 0 | Both operations succeeded with stock 0; address and undefined-behaviour sanitizers reported no errors |

The three required Q4 boundaries can be reproduced from a fresh checkout
using the `docs/q4_verification.cpp` example and commands in
[README.md](README.md#q4-debug-program). Its six independently reported cases
cover insufficient stock, exact stock, busy-station skipping, no idle
station, invalid quantities, and first-idle rejection followed by retry. Each
case checks the real controller, not a copied implementation. The example
also leaves the supplied demonstration `main` and course tests unchanged.
It was compiled and run during the documentation review on 2026-11-29 and
printed `Q4 BOUNDARY 6/6`, both normally and with address/undefined-behaviour
sanitizers enabled. The sanitizer run reported no errors.

The supplemental checks were run on macOS on 2026-11-29 against the actual
core sources and the Q4 controller, using a temporary C++17 harness with
AddressSanitizer and UndefinedBehaviorSanitizer. All 11 test groups and 128
assertions passed. These are additional local checks, not the course's hidden
tests. The Q4 harness included the supplied source with its original `main`
renamed, so the production class implementation was exercised directly.

The local build commands and expected outputs are documented in
[`docs/README.md`](README.md).
