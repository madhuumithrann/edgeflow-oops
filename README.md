# EdgeFlow

**Edge Server Load Balancing Simulator | Object-Oriented Programming — End Semester Project**

EdgeFlow is an interactive, local simulation of request routing across heterogeneous edge servers. The C++17 engine makes every allocation decision and computes the metrics; a browser dashboard visualizes the resulting state. It extends the mid-semester console simulator rather than replacing its core object-oriented model.

![EdgeFlow dashboard](docs/dashboard.png)

*Actual dashboard rendered using the C++ simulation output in the report preparation environment.*

## Mid-semester to end-semester evolution

| Area | Mid-semester | End-semester |
|---|---|---|
| Interface | Console menu | Interactive browser dashboard |
| Scheduling | Capacity-aware Round Robin | Round Robin and Least Loaded, plus optional priority protection |
| Nodes | Single server type | Standard, high-performance and low-power servers |
| Requests | Workload and request ID | Normal, priority and bulk requests |
| Load management | Basic acceptance and rejection | Explicit workload release, dynamic node addition, reset |
| OOP concepts | Encapsulation, composition, dynamic memory, operator overloading | Retained concepts plus inheritance, polymorphism, abstraction, templates and exceptions |
| Build | Manual compilation | Isolated automatic compilation with diagnostic log |

## Architecture and project structure

```mermaid
flowchart LR
    A[Browser dashboard] --> B[Local Python HTTP bridge]
    B --> C[C++ simulation engine]
    C --> D[LoadBalancer and strategies]
    D --> E[EdgeServer hierarchy]
    C --> F[Request hierarchy]
    C --> G[Metrics and templates]
    C -->|JSON state| B
    B --> A
```

| File | Responsibility |
|---|---|
| `main.cpp` | C++ command interface and JSON output |
| `edgeserver.h/.cpp` | Server types, workload management and capacity |
| `request.h/.cpp` | Request objects and specialized request types |
| `loadbalancer.h/.cpp` | Server ownership, scheduling and priority policy |
| `load_metrics.h/.cpp` | Utilization, comparison and aggregation |
| `app.html` | Dashboard and interactive visualization |
| `server.py` | Local HTTP bridge to the persistent C++ process |
| `build_engine.py` | Isolated compiler and build diagnostics |
| `test_engine.py` | Reproducible C++ regression scenarios |
| `RUN_WINDOWS.bat` | Windows launcher |

## Run on Windows

1. Clone this repository or download and extract its source ZIP. Open the folder containing `server.py` in VS Code.
2. In the terminal, verify `g++ --version` and `python --version` (or `py -3 --version`). Install a GCC/MinGW-w64 C++ compiler and Python 3 if either is missing. Both must be on PATH. No pip/npm installation is needed.
3. Double-click `RUN_WINDOWS.bat`, or run `python server.py` from the project folder (use `py -3 server.py` if needed). The launcher copies the C++ sources into a fresh temporary build directory, compiles each file separately, checks that the engine starts, and opens the browser at **http://127.0.0.1:8765**. Keep the terminal open; Ctrl+C stops the simulator.

Do not open `app.html` directly or use Live Server: the dashboard requires the local API. If the automatic browser does not open, copy the address into your browser. If port 8765 is already occupied, stop the other running EdgeFlow instance. If compilation fails, open `build.log` in the project folder; it shows the exact source file or linking stage and compiler diagnostics. To check compilation alone, run `python server.py --build-only`. The launcher removes the temporary executable on normal exit.

Linux/macOS with GCC: `python3 server.py` (a working C++17 g++ compiler is required).

## Runtime data flow

`Browser (app.html) → localhost HTTP (server.py) → C++ process (main.cpp) → Request / LoadBalancer / EdgeServer / metrics → JSON response → Browser`

Python only translates validated HTTP inputs into simple commands and sends back the C++ JSON. JavaScript renders the state and creates random inputs for burst/auto mode; the allocation and load metrics are calculated by C++.

## Presentation demo (about 3 minutes)

1. Reset; click **Presentation** for full screen. Point out the four heterogeneous servers: effective capacities 100, 150, 80 and 100 (430 units total).
2. Choose Round Robin and dispatch a workload of 25 four times. Observe EF-01 → EF-02 → EF-03 → EF-04. Each node has 25 units; total utilization is 100/430 = 23.26%.
3. Switch to Least Loaded and send another 25. EF-02 is selected because its percentage load is lowest (25/150).
4. Send workload 999 to demonstrate rejection. No node can fit it. The rejected request counter increases but total load stays unchanged.
5. Release 20 units on EF-02; the utilization decreases. Add a high-performance node with ID 5, base capacity 100; effective capacity increases by 125. This demonstrates scaling and inheritance.
6. Optionally reset, send workloads 100, 140, 80 and 100 using Round Robin; total utilization is 420/430 = 97.67%. Enable priority protection. A normal request of 5 units is rejected even though EF-02 has space; a priority-5 request of 5 units is accepted.

## OOP viva guide

| Concept | Example in source |
|---|---|
| Encapsulation | EdgeServer and Request data, getters, validation methods |
| Constructors/destructors | Request, EdgeServer, LoadBalancer; virtual destructors |
| Inheritance | HighPerformanceServer, LowPowerServer, PriorityRequest, BulkRequest, PriorityLoadBalancer |
| Runtime polymorphism | `getEffectiveCapacity()`, `assignRequest()`, `dispatch()` |
| Abstraction | `BalancingStrategy`, `Printable`, `Loggable`, `BaseMetrics` |
| Function overloading | `accept_req`, `release_req` |
| Operator overloading | `<<`, `>`, `==`, `+`, `[]` |
| Static members | Request IDs, total created requests, server count |
| Templates | `StatTracker<T>`, `BoundedHistory<T>`, `MetricWindow<T>`, `clampValue()` |
| Exception handling | Invalid capacity, duplicate IDs, invalid release, strict request acceptance |
| Dynamic memory | LoadBalancer owns a growing array of server pointers; deletes servers and strategy |

The original classes and separate .h/.cpp layout are retained. No STL containers or sorting algorithms are required in the revised C++ code; standard strings and streams are used. The metrics `+` operator is a pairwise comparison/combine demonstration, not used to calculate live utilization. Request IDs are unique within a running process, so reset clears counters and nodes but does not rewind the ID generator.

## Algorithms and definitions

- Round Robin: start from the next node, try at most N nodes, advance after success. O(N) worst case.
- Least Loaded: choose the feasible node with the lowest current load / effective capacity. O(N) scan.
- Priority protection: optional policy rejects priorities below 3 once utilization is at least 80%; it does not preempt existing requests.
- High-performance capacity = base + floor(base/4). Low-power capacity = max(1, floor(0.8 × base)).
- Network utilization = 100 × sum(current load) / sum(effective capacity).
- Accepted/rejected counts refer to submitted allocation requests, not individual tasks within a bulk request. Per-node rejection attempts can differ from network rejection counts. Releasing load does not erase the historical acceptance count.
- Burst/auto traffic creates simulated workloads. Units persist until released; no real processing duration or network latency is modeled. The dashboard event log and graph track actions during the current page session.

## Optional C++ only run

```powershell
g++ -std=c++17 main.cpp edgeserver.cpp request.cpp loadbalancer.cpp load_metrics.cpp -o edgeflow.exe
.\edgeflow.exe
```

Type `state`, `request normal 25 1`, `strategy least`, `request bulk 10 3`, `release 1 10`, `priority on`, `add high 5 100`, `reset`, or `exit`. Output is JSON for the dashboard.

## Verification

Run `python test_engine.py` (it compiles automatically) to test the core scenarios. The test launches an independent simulator, so it does not affect dashboard state. The application was compiled and core logic/API tested in a Linux environment; The revised Windows launcher was also confirmed to run by a project member. Full automated browser coverage has not been established.

## Team and responsibilities

| Roll number | Assigned contribution |
|---|---|
| CS25B2036 | Server management: server classes, capacity, workload validation and module testing |
| CS25B1066 | Request handling and load balancing: request classes, assignment strategies and algorithm tests |
| CS25B1013 | Metrics and operator overloading: utilization, comparison, reporting and metric tests |
| CS25B2053 | Integration, testing and report: application entry point, dashboard integration, build fixes, documentation and demonstration |

## Limitations and future work

EdgeFlow uses abstract workload units and in-memory state. It does not send actual network traffic, measure real CPU utilization, simulate processing time, or persist state across restarts. Potential extensions include discrete-event request completion, latency-aware scheduling, persistent logs and comparative experiments with reproducible workloads.

## Submission

The repository contains source code, documentation and reproducible tests. Compiled executables, object files, local logs and Python cache files are excluded. The mid-semester history is retained in Git.
