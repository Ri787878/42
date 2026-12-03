*This project has been created as part of the 42 curriculum by ridias.*

# Codexion

## Description

Codexion is a multithreaded C simulation of coders sharing adjacent pairs of dongles before compiling. Each coder is represented by a thread, each dongle is represented by shared state, and a monitor thread tracks burnout and overall simulation completion.

A coder must hold both adjacent dongles to compile. A compile is followed by debugging and refactoring unless the coder has reached the required compile count. Dongles remain unavailable for a cooldown period after use, and the simulation stops when every coder finishes or a coder burns out.

The project implements two compile request schedulers:

- **FIFO:** selects the waiting request with the smallest request sequence.
- **EDF:** selects the waiting coder with the earliest deadline, defined as `tm_lst_compile + tm_burnout`; ties are resolved by request sequence.

## Instructions

### Compilation

From the repository root:

```sh
make
```

This produces the `codexion` executable. The implemented make commands are:

```sh
make clean
make fclean
make re
```

### Execution

```sh
./codexion <number_of_coders> <time_to_burnout> <time_to_compile> <time_to_debug> <time_to_refactor> <number_of_compiles> <dongle_cooldown> <fifo|edf>
```

All durations and cooldown values are in milliseconds.

Example:

```sh
./codexion 4 800 200 100 150 2 50 edf
```

Each coder is assigned the dongle with the same index and the following dongle, wrapping around at the last dongle. Thus, with four coders, coder 1 uses dongles 1 and 2, while coder 4 uses dongles 4 and 1.

The application writes one event per line to standard output:

```text
<elapsed_ms> <coder_id> <event>
```

Typical events include:
 - "has taken a dongle";
 - "is compiling";
 - "is debugging";
 - "is refactoring";
 - "burned out".

### Schedulers

#### FIFO

FIFO compares `request_sequence`, a monotonically increasing value assigned whenever a coder requests dongles. The waiting coder with the oldest sequence is selected first. This prevents older compile requests from being repeatedly overtaken by newer ones.

#### EDF

EDF compares the deadline `last_compile_start + time_to_burnout`. The earliest deadline is chosen, and request sequence is used as a tie-breaker. This prioritizes a coder that is closest to burnout, while remaining deterministic for simultaneous or equal-deadline requests.

#### Coder Work Cycle

1. Register a compile request and enter `WAITING`.
2. Wait until this coder is selected and both adjacent dongles are free and off cooldown.
3. Mark both dongles in use, log the dongle acquisition and compile events, and enter `COMPILING`.
4. Compile for `time_to_compile`.
5. Release both dongles and apply `dongle_cooldown`.
6. Enter `DEBUGGING`, wait for `time_to_debug`, enter `REFACTORING`, and wait for `time_to_refactor`.
7. Repeat until the required compile count is reached, at which point the coder enters `DONE`.

Debugging and refactoring do not hold dongles, so they can overlap between coders.

### Blocking Cases Handled

#### Deadlock prevention

The implementation prevents a circular wait for dongles. Each acquire operation is performed under `coordinator_mutex`, and both adjacent dongles are inspected and acquired together. A coder never waits for a second dongle after taking only the first. The same coordinator lock serializes state changes, resource checks, and resource acquisition. For a one-coder simulation, the left and right dongle pointers are the same, so that coder cannot compile and can continue to the monitor's burnout condition.

#### Coffman's conditions

- **Mutual exclusion:** dongles have an `in_use` flag protected by the coordinator mutex.
- **Hold and wait:** there is no partial acquisition; a coder does not hold one dongle while waiting to acquire the other.
- **No preemption:** the implementation instead prevents unsafe acquisition, waits for cooldown, and releases resources normally after compiling.
- **Circular wait:** no compiler follows a chain of dongle dependencies. At most the two adjacent dongles are considered, and the scheduler selects one waiting coder at a time.

### Starvation prevention

FIFO orders waiting requests by monotonically increasing sequence numbers. EDF remains deterministic by using request sequence as a tie-breaker. State broadcasts wake waiting coders whenever work or resource availability changes.

### Cooldown handling

When a compile finishes, `available_at_ms` is set to the elapsed time plus `dongle_cooldown` for both released dongles. Coder selection also requires both dongles to be outside cooldown. The head waiting coder receives a timed condition wait until the later of the two dongles becomes available; other waiting coders wait for the next state broadcast.

### Precise burnout detection

The monitor uses `CLOCK_MONOTONIC` elapsed milliseconds and checks:

```c
elapsed - tm_lst_compile >= tm_burnout
```

for every coder whose state is not `DONE`. `tm_lst_compile` is updated when a compile starts and remains zero for an idle or unstarted coder, allowing the monitor to detect initial inactivity. The check occurs at 1 ms monitor intervals and uses the shared coordinator mutex, so it cannot race with updates to coder state or compile start time. When burnout is found, the monitor logs the event and broadcasts stop notification while holding the mutex.

### Log serialization

All application events are printed through `log_event_locked()`. Although output to `stdout` is passed through a single call, the surrounding calls are made while `coordinator_mutex` is held. This serializes state-changing events and prevents monitor and coder threads from interleaving shared-state updates and log decisions.

## Thread Synchronization Mechanisms

### `pthread_mutex_t`

`t_codex` contains one `coordinator_mutex`. It protects all shared state associated with the coordinator, including:

- `stop_requested`;
- coder states, compile counts, and last compile starts;
- dongle `in_use` flags and cooldown timestamps;
- waiting scheduler requests and request sequences;
- monitor and coder coordination.

Every coder action that reads or modifies this state locks the mutex first. The monitor holds the same mutex while inspecting burnout and while broadcasting a stop. This means no coder can mark a dongle in use or finish a compile while the monitor is reading a stale, partially updated state.

### `pthread_cond_t`

`t_codex` contains one `coordinator_changed` condition variable. It is used as a custom, broadcast-based event mechanism:

- Coders broadcast after changing state, taking or releasing dongles, or finishing an action.
- The monitor broadcasts to request global shutdown on failure or burnout.
- Waiting coders call `pthread_cond_wait()` or `pthread_cond_timedwait()` to release the mutex while suspended and reacquire it when awakened.
- The main runtime thread waits on the same condition and exits when `stop_requested` becomes true.

Timed waits are used for compile/debug/refactor durations and for cooldown deadlines. This avoids busy-waiting while preserving repeated elapsed-time checks when a broadcast or timeout occurs. `pthread_cond_wait()` loops recheck `stop_requested`, preventing stale notifications or spurious wakeups from continuing the simulation.

### Race prevention examples

- A coder registers `WAITING`, then another waits under the same mutex to ensure the scheduler sees a consistent state.
- Dongle availability is tested and both dongles are marked in use in the same critical section.
- Compile completion updates compile count and releases dongles while holding the mutex, followed by a broadcast.
- `finish_compile()` checks and applies the all-coders-done stop condition atomically.
- The monitor cannot miss a new compile start or stop state because all such updates occur under the coordinator mutex and broadcast the condition.
- Thread creation and cleanup use `coder_threads_started` and join all coder threads before joining the monitor and destroying synchronization objects.

## Stop Conditions

The simulation stops when:

- every coder reaches `number_of_compiles`; or
- the monitor detects that a non-`DONE` coder has exceeded `time_to_burnout` since its last compile start.

Internal stop notifications set `stop_requested` and broadcast `coordinator_changed`. The runtime loop wakes, the main thread joins each coder and the monitor, and initialized synchronization objects and allocated arrays are destroyed.

## Error Codes

- -1 : argument or configuration validation error reported through stderr.
- -20 : null argument/configuration input or a missing eighth argument in the parser.
- -30 : failed or unexpected null initialization.
- -31 : failed to allocate dongle or coder arrays.
- -32 : failed to create the monitor thread.
- -34 : failed while creating a coder thread.

The CLI requires exactly eight arguments after the program name. Coder count must be greater than zero and fit in `int`; numeric values must be valid non-negative integers. The parser rejects a coder count of zero and rejects unknown scheduler names.

## Resources

- [`pthread_create`, `pthread_join`, and pthread threading overview](https://man7.org/linux/man-pages/man3/pthread_create.3.html)
- [`pthread_mutex_t`](https://man7.org/linux/man-pages/man3/pthread_mutex_init.3.html)
- [`pthread_cond_t` and timed condition waits](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3.html)
- [`clock_gettime`](https://man7.org/linux/man-pages/man3/clock_gettime.3.html)
- [Multithreading in C](https://www.geeksforgeeks.org/c/multithreading-in-c/)
- [C multithreading examples](https://www.geeksforgeeks.org/c/thread-functions-in-c-c/)
- [`gettimeofday`](https://man7.org/linux/man-pages/man3/gettimeofday.3.html)
- [Linux pthread tutorials](https://linuxhint.com/linux_pthread_create_tutorial/)

### AI usage

AI was used as a programming assistant to explain pthread synchronization behavior, and reviewer for the ReadME for clearer understanding. It was not used to replace local testing or validation.