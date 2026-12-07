#include "edgeserver.h"
using namespace std;

int EdgeServer::totalServers = 0;

EdgeServer::EdgeServer() {
    this->server_ID = 0;
    this->capacity = 10;
    this->curr_load = 0;
    this->acc_req = 0;
    this->rej_req = 0;

    this->totalServers++;
}

EdgeServer::EdgeServer(int ID, int cap) {
    if (ID < 0)
        throw InvalidServerConfigException(
            "Server ID cannot be negative");

    if (cap <= 0 || cap > 1000000)
        throw InvalidServerConfigException(
            "Capacity must be between 1 and 1000000");

    this->server_ID = ID;
    this->capacity = cap;
    this->curr_load = 0;
    this->acc_req = 0;
    this->rej_req = 0;

    this->totalServers++;
}

EdgeServer::EdgeServer(const EdgeServer& other) {
    this->server_ID = other.server_ID;
    this->capacity = other.capacity;
    this->curr_load = other.curr_load;
    this->acc_req = other.acc_req;
    this->rej_req = other.rej_req;
    this->utilHistory = other.utilHistory;

    this->totalServers++;
}

EdgeServer::~EdgeServer() {
    this->totalServers--;
}

int EdgeServer::getEffectiveCapacity() const {
    return this->capacity;
}

string EdgeServer::getType() const {
    return "Standard";
}

bool EdgeServer::accept_req(int workload) {
    if (workload <= 0 ||
        workload > this->getEffectiveCapacity() - this->curr_load) {

        this->rej_req++;
        return false;
    }

    this->curr_load += workload;
    this->acc_req++;

    this->utilHistory.add(this->getUtilization());

    return true;
}

bool EdgeServer::accept_req(int workload, bool strict) {
    if (strict) {
        this->accept_req_strict(workload);
        return true;
    }

    return this->accept_req(workload);
}

void EdgeServer::accept_req_strict(int workload) {
    if (workload <= 0) {
        throw InvalidWorkloadException(
            "Workload must be positive, got " + to_string(workload));
    }

    if (!this->accept_req(workload)) {
        throw CapacityExceededException(
            "Server #" + to_string(this->server_ID) +
            " cannot take workload " + to_string(workload));
    }
}

void EdgeServer::release_req(int workload) {
    if (workload <= 0) {
        throw InvalidWorkloadException(
            "Release amount must be positive");
    }

    if (workload > this->curr_load) {
        throw InvalidWorkloadException(
            "Cannot release more workload than current load");
    }

    this->curr_load -= workload;

    this->utilHistory.add(this->getUtilization());
}

void EdgeServer::release_req() {
    if (this->curr_load > 0)
        this->release_req(1);
}

int EdgeServer::getserver_ID() const {
    return this->server_ID;
}

int EdgeServer::getcapacity() const {
    return this->capacity;
}

int EdgeServer::getcurr_load() const {
    return this->curr_load;
}

int EdgeServer::getacc_req() const {
    return this->acc_req;
}

int EdgeServer::getrej_req() const {
    return this->rej_req;
}

double EdgeServer::getUtilization() const {
    if (this->getEffectiveCapacity() == 0)
        return 0.0;

    return (static_cast<double>(this->curr_load)
            / this->getEffectiveCapacity()) * 100.0;
}

const StatTracker<double>& EdgeServer::getHistory() const {
    return this->utilHistory;
}

int EdgeServer::getTotalServers() {
    return totalServers;
}

EdgeServer& EdgeServer::resetServer() {
    this->curr_load = 0;
    this->acc_req = 0;
    this->rej_req = 0;
    this->utilHistory = StatTracker<double>();

    return *this;
}

void EdgeServer::display_status() const {
    cout << "[" << this->getType() << "] EdgeServer ID: "
         << this->server_ID << endl;

    cout << "Capacity: " << this->capacity
         << " (Effective: " << this->getEffectiveCapacity()
         << ")" << endl;

    cout << "Current Load: " << this->curr_load << endl;

    cout << "Utilization: "
         << this->getUtilization() << "%" << endl;

    cout << "Accepted Requests: "
         << this->acc_req << endl;

    cout << "Rejected Requests: "
         << this->rej_req << endl;

    if (this->utilHistory.count() > 0) {
        cout << "Peak Utilization: "
             << this->utilHistory.getMax() << "%" << endl;

        cout << "Average Utilization: "
             << this->utilHistory.getAverage() << "%" << endl;
    }
}

string EdgeServer::summary() const {
    return this->getType() + " server #" +
           to_string(this->server_ID) +
           " load " + to_string(this->curr_load) +
           "/" + to_string(this->getEffectiveCapacity());
}

bool EdgeServer::operator>(const EdgeServer& other) const {
    return this->getUtilization() > other.getUtilization();
}

bool EdgeServer::operator==(const EdgeServer& other) const {
    return this->getUtilization() == other.getUtilization();
}

ostream& operator<<(ostream& os, const EdgeServer& s) {
    os << s.summary();
    return os;
}

HighPerformanceServer::HighPerformanceServer(int ID, int cap)
    : EdgeServer(ID, cap) {

    this->burst_count = 0;
}

HighPerformanceServer::~HighPerformanceServer() {}

int HighPerformanceServer::getEffectiveCapacity() const {
    return this->capacity + this->capacity / 4;
}

bool HighPerformanceServer::accept_req(int workload) {
    bool wasOverCapacity =
        (workload > this->capacity - this->curr_load);

    bool ok = EdgeServer::accept_req(workload);

    if (ok && wasOverCapacity)
        this->burst_count++;

    return ok;
}

string HighPerformanceServer::getType() const {
    return "HighPerformance";
}

int HighPerformanceServer::getBurstCount() const {
    return this->burst_count;
}

void HighPerformanceServer::display_status() const {
    EdgeServer::display_status();

    cout << "Burst Requests: "
         << this->burst_count << endl;
}

LowPowerServer::LowPowerServer(int ID, int cap)
    : EdgeServer(ID, cap) {}

LowPowerServer::~LowPowerServer() {}

int LowPowerServer::getEffectiveCapacity() const {
    int reduced = this->capacity * 8 / 10;
    return reduced > 0 ? reduced : 1;
}

string LowPowerServer::getType() const {
    return "LowPower";
}


EdgeServer& HighPerformanceServer::resetServer() {
    EdgeServer::resetServer();
    burst_count = 0;
    return *this;
}
