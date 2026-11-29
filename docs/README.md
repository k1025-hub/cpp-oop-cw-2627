# Operation and verification

This guide starts at the repository root. The core library uses only C++17
and the standard library; ROS 2 is required only for the separate demo.

## Prerequisites

For the local checks, make a C++17 compiler, CMake 3.16 or later, a build tool
such as Make, and Python 3 available in the shell. Check the tools with:

```bash
c++ --version
cmake --version
python3 --version
```

The ROS demo additionally requires Ubuntu 24.04 with ROS 2 Jazzy, `rclcpp`,
`std_msgs`, the ROS launch tools, and `colcon` already installed. Run the ROS
commands in Bash. They are not commands for an ordinary macOS installation.

## Local build and test

In a fresh checkout, run these commands from the repository root:

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/public_tests
./build/core_demo
./build/debug_task
python3 tools/validate_structure.py
```

`public_tests` should print `PUBLIC 2/2`; the structure check should print
`Structure OK`. `core_demo` prints the coursework version and exits with
status 0.

`core_demo` is a small smoke check: it prints the version and constructs the
core objects. The event-driven end-to-end demonstration is the ROS demo.

To repeat a clean local build without removing an existing build directory,
use this independent check, also from the repository root:

```bash
cw2_check_build="$(mktemp -d "${TMPDIR:-/tmp}/cw2-check.XXXXXX")"
cmake -S . -B "$cw2_check_build"
cmake --build "$cw2_check_build" --parallel 4
ctest --test-dir "$cw2_check_build" --output-on-failure
"$cw2_check_build/public_tests"
"$cw2_check_build/core_demo"
"$cw2_check_build/debug_task"
python3 tools/validate_structure.py
```

The generated files remain in the displayed temporary build path, outside
the source tree. For the supplied one-command check in the regular `build/`
directory, run `bash tools/check.sh`.

### Local verification record (2026-11-29)

Verified on macOS with AppleClang 17.0.0 and CMake 4.4.5, starting with a
new `build/` directory. `bash tools/check.sh` configured and built all local
targets, and CTest passed both registered tests (2/2). The additional commands
above produced `PUBLIC 2/2`, `AIM OOP CW2 1.0`, `S1 no 5 yes 0`, and
`Structure OK`, respectively, and all exited with status 0.

A separate local boundary harness passed 11 groups and 128 assertions with
AddressSanitizer and UndefinedBehaviorSanitizer enabled. The cases and results
are recorded in [DESIGN.md](DESIGN.md).

During the documentation review, the isolated clean-build commands below the
main build procedure were also run successfully. The included
[Q4 verification example](q4_verification.cpp) printed `Q4 BOUNDARY 6/6` in
both a normal build and an address/undefined-behaviour sanitized build.

### ROS 2 runtime verification (2026-11-29)

Verified on Ubuntu 24.04 (noble) with ROS 2 Jazzy and `colcon`. After sourcing `/opt/ros/jazzy/setup.bash`, building `ros2_ws` with `colcon build --symlink-install`, and sourcing `install/setup.bash`, `ros2 launch warehouse_dispatch warehouse_demo.launch.py` completed successfully.

The dispatcher printed:

```text
ACCEPT O1 S1
ACCEPT O2 S2
REJECT O3
COMPLETE O1
REJECT O4
WAITED 1

```

Both `warehouse_dispatcher` and `warehouse_simulator` exited cleanly. After launch returned, `ros2 node list` produced no output, confirming that no ROS nodes remained.

## Q4 debug program

Run the isolated legacy-controller scenario with:

```bash
./build/debug_task
```

The coursework records this initial output for the defective program:

```text
S1 no -1 yes 0
```

The corrected program must produce:

```text
S1 no 5 yes 0
```

To reproduce the three required Q4 boundaries and three additional checks,
compile the documentation example against the actual legacy controller:

```bash
cw2_q4_check="$(mktemp -d "${TMPDIR:-/tmp}/cw2-q4-check.XXXXXX")"
c++ -std=c++17 -Wall -Wextra -Wpedantic docs/q4_verification.cpp \
  -o "$cw2_q4_check/q4_verification"
"$cw2_q4_check/q4_verification"
```

Expected output:

```text
PASS insufficient stock
PASS exact stock
PASS busy station skipped
PASS no idle station
PASS invalid quantities
PASS first-idle rejection and retry
Q4 BOUNDARY 6/6
```

This is a standalone documentation example, not a change to the course tests
or CMake targets. It includes `src/debug/main.cpp` with the demonstration
`main` renamed; the controller itself is the production implementation.

## ROS 2 demo

The demo was designed for Ubuntu 24.04 and ROS 2 Jazzy. From the repository
root, load ROS, build the workspace, load its overlay, and launch both nodes:

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_dispatch warehouse_demo.launch.py
```

The simulator code waits 1 second during construction and then publishes the
following events at 300 ms timer intervals. The required results are:

| Input event | Expected result |
| --- | --- |
| `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| `ORDER O3 SKU-A 2` | `REJECT O3` |
| `COMPLETE O1` | `COMPLETE O1` |
| `ORDER O4 SKU-A 3` | `REJECT O4` |
| `WAIT 1` | `WAITED 1` |

The expected acceptance outcome is that both nodes exit after `WAIT 1` and
`ros2 launch` returns to the shell. The dispatcher requests shutdown when it
handles `WAIT`; the simulator requests shutdown on the timer tick after its
last publication. 
The Ubuntu runtime check has been completed. The verified environment, six observed results, clean launch return, and empty `ros2 node list` result are recorded in the “ROS 2 runtime verification (2026-11-29)” section above.

The dispatcher owns the inventory and calls the shared core's public
interfaces; the simulator only publishes the fixed events. The root build
names its core target `aim_oop_core`; the supplied ROS build names its target
`warehouse_core` and compiles the same five core source files. The ROS node does not directly link a target named `aim_oop_core` in the supplied template.

After the launch command returns, check:

```bash
ros2 node list
```

Neither `/warehouse_simulator` nor `/warehouse_dispatcher` should remain.

### AI session records and audit availability

AI assistance for this coursework was used on Windows and macOS hosts, whereas ROS 2 verification was performed in an Ubuntu virtual machine. The repository retains the required Agent Session Commit bundle in `.agent-sessions/bundles/`. Raw session files and account-data exports are not committed because they may contain unrelated conversations and sensitive local information.

For supplementary audit, a full ChatGPT data export has been requested from the account used for these sessions. When the export link is received, the original, unmodified records can be made available to the teaching team on request.

During Ubuntu verification, the Windows Codex session directory was mounted read-only through a VirtualBox shared folder. A Custom-agent configuration was tried with `/media/sf_sessions` as an access source. It does not modify raw session data or treat an unverified session as archived; sessions whose recorded project path cannot be verified as this checkout may be skipped.

## Failure notes

- **ROS or colcon command missing:** in an Ubuntu Bash terminal, run
  `source /opt/ros/jazzy/setup.bash`, then `command -v ros2` and
  `command -v colcon`. If the setup file or either command is still missing, the prerequisite installation is incomplete; sourcing alone cannot install the missing tools.
- **Old code or wrong package selected:** from the repository root, run
  `(cd ros2_ws && colcon build --symlink-install)`, then
  `source ros2_ws/install/setup.bash` and
  `ros2 pkg prefix warehouse_dispatch`. Check that the prefix points inside this repository's ROS workspace before relaunching. This avoid relying on another checkout's overlay and does not require deleting build outputs.
- **Launch hangs or an event seems missing:** before another launch, open a second Ubuntu Bash terminal at the repository root, run
  `source /opt/ros/jazzy/setup.bash`,
  `source ros2_ws/install/setup.bash`, and
  `ros2 topic echo /warehouse_events std_msgs/msg/String`. Launch from the first terminal and check whether the observer sees `WAIT 1`. In a similarly sourced terminal, use `ros2 node list` to identify remaining nodes. The event stream is short, so start the observer before launch; a late observe cannot establish that earlier events were never sent. Stop the observer with Ctrl+C afterward. A remaining node or missing result is a symptom to investigate, not proof of a single particular cause.
