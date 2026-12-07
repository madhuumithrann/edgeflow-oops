#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include "load_metrics.h"
using namespace std;

// A simple command interface. The browser sends commands through server.py.
// All allocation decisions and metrics are calculated here in C++.
class Simulator {
private:
    PriorityLoadBalancer* lb;

public:
    Simulator() : lb(nullptr) { reset(); }
    ~Simulator() { delete lb; }
    void reset() {
        delete lb;
        lb = new PriorityLoadBalancer();
        lb->setPriorityEnabled(false);
        lb->addServer(new EdgeServer(1, 100));
        lb->addServer(new HighPerformanceServer(2, 120));
        lb->addServer(new LowPowerServer(3, 100));
        lb->addServer(new EdgeServer(4, 100));
    }

    void state(bool ok = true, string message = "Ready", int assigned = -1,
               int requestId = -1, int work = 0, bool decision = false) {
        metrics m;
        m.calculateMetrics(*lb);
        EdgeServer* most = m.findMostLoadedServer(*lb);
        EdgeServer* least = m.findLeastLoadedServer(*lb);
        int totalLoad = 0, totalCapacity = 0;
        // Messages are controlled strings; no user text is interpolated into JSON.
        cout << fixed << setprecision(2);
        cout << "{\"ok\":" << (ok ? "true" : "false")
             << ",\"message\":\"" << message << "\",\"assigned\":" << assigned
             << ",\"requestId\":" << requestId << ",\"work\":" << work
             << ",\"decision\":" << (decision ? "true" : "false")
             << ",\"strategy\":\"" << lb->getStrategyName() << "\""
             << ",\"priorityEnabled\":" << (lb->isPriorityEnabled() ? "true" : "false")
             << ",\"priorityRejected\":" << lb->getLowPriorityRejected()
             << ",\"accepted\":" << m.getAcceptedRequests()
             << ",\"rejected\":" << m.getRejectedRequests()
             << ",\"utilization\":" << m.getOverallUtilization()
             << ",\"most\":" << (most ? most->getserver_ID() : -1)
             << ",\"least\":" << (least ? least->getserver_ID() : -1)
             << ",\"servers\":[";
        for (int i = 0; i < lb->getServerCount(); i++) {
            EdgeServer* s = lb->getServer(i);
            if (i > 0) cout << ',';
            totalLoad += s->getcurr_load();
            totalCapacity += s->getEffectiveCapacity();
            cout << "{\"id\":" << s->getserver_ID() << ",\"type\":\"" << s->getType()
                 << "\",\"capacity\":" << s->getEffectiveCapacity()
                 << ",\"base\":" << s->getcapacity() << ",\"load\":" << s->getcurr_load()
                 << ",\"util\":" << s->getUtilization() << ",\"accepted\":" << s->getacc_req()
                 << ",\"rejectedAttempts\":" << s->getrej_req() << '}';
        }
        cout << "],\"load\":" << totalLoad << ",\"capacity\":" << totalCapacity << "}" << endl;
    }

    void command(string line) {
        istringstream input(line);
        string cmd, type;
        input >> cmd;
        if (cmd == "state") state();
        else if (cmd == "reset") { reset(); state(true, "Simulation reset"); }
        else if (cmd == "strategy") {
            input >> type;
            if (type == "rr") lb->setStrategy(new RoundRobinStrategy());
            else if (type == "least") lb->setStrategy(new LeastLoadedStrategy());
            else { state(false, "Unknown strategy"); return; }
            state(true, "Strategy updated");
        }
        else if (cmd == "priority") {
            input >> type;
            if (type != "on" && type != "off") { state(false, "Invalid priority mode"); return; }
            lb->setPriorityEnabled(type == "on");
            state(true, "Priority protection updated");
        }
        else if (cmd == "request") {
            int work, arg;
            if (!(input >> type >> work >> arg) || work < 1 || work > 1000000 ||
                (type != "normal" && type != "priority" && type != "bulk") ||
                (type == "priority" && (arg < 1 || arg > 5)) ||
                (type == "bulk" && (arg < 1 || arg > 100))) {
                state(false, "Invalid request input"); return;
            }
            Request* req;
            if (type == "priority") req = new PriorityRequest(work, arg);
            else if (type == "bulk") req = new BulkRequest(work, arg);
            else req = new Request(work);
            int id = -1;
            int before = lb->getLowPriorityRejected();
            bool accepted = lb->assignRequest(*req, &id);
            state(accepted, accepted ? "Request routed" : (lb->getLowPriorityRejected() > before ?
                  "Priority protection: low priority blocked" : "No server has enough free capacity"),
                  id, req->getId(), req->getEffectiveWorkload(), true);
            delete req;
        }
        else if (cmd == "release") {
            int id, work;
            if (!(input >> id >> work) || work < 1) { state(false, "Invalid release amount"); return; }
            for (int i = 0; i < lb->getServerCount(); i++) {
                EdgeServer* s = lb->getServer(i);
                if (s->getserver_ID() == id) {
                    s->release_req(work);
                    state(true, "Workload released", id); return;
                }
            }
            state(false, "Server not found");
        }
        else if (cmd == "add") {
            int id, cap;
            if (!(input >> type >> id >> cap) || id < 1 || id > 999 || cap < 1 || cap > 10000 || lb->getServerCount() >= 12) {
                state(false, "Invalid server configuration or node limit reached"); return;
            }
            if (type == "standard") lb->addServer(new EdgeServer(id, cap));
            else if (type == "high") lb->addServer(new HighPerformanceServer(id, cap));
            else if (type == "low") lb->addServer(new LowPowerServer(id, cap));
            else { state(false, "Unknown server type"); return; }
            state(true, "Server added", id);
        }
        else state(false, "Unknown command");
    }
};

int main() {
    Request::setVerbose(false); // Keep the JSON output free of destructor messages.
    Simulator simulator;
    string line;
    while (getline(cin, line)) {
        if (line == "exit") break;
        try { simulator.command(line); }
        catch (const InvalidServerConfigException&) { simulator.state(false, "Invalid or duplicate server ID"); }
        catch (const InvalidWorkloadException&) { simulator.state(false, "Release exceeds current workload"); }
        catch (const exception&) { simulator.state(false, "Operation failed"); }
    }
    return 0;
}
