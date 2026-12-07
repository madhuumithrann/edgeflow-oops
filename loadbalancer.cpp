#include <iostream>
#include <iomanip>
#include "loadbalancer.h"
using namespace std;

static double loadPercent(const EdgeServer* s)
{
    int cap = s->getEffectiveCapacity();
    if (cap <= 0) return 100.0;
    return 100.0 * static_cast<double>(s->getcurr_load()) / cap;
}

RoundRobinStrategy::RoundRobinStrategy() : nextIndex(0)
{
}

bool RoundRobinStrategy::dispatch(const Request& req, EdgeServer** servers,
                                  int count, int& chosenIndex)
{
    for (int tried = 0; tried < count; tried++)
    {
        int idx = (nextIndex + tried) % count;
        if (servers[idx]->accept_req(req.getEffectiveWorkload()))
        {
            nextIndex = (idx + 1) % count;
            chosenIndex = idx;
            return true;
        }
    }
    return false;
}

string RoundRobinStrategy::getName() const { return "Round Robin"; }

bool LeastLoadedStrategy::dispatch(const Request& req, EdgeServer** servers,
                                   int count, int& chosenIndex)
{
    // Choose the least utilized server that has enough free capacity.
    int best = -1;
    int work = req.getEffectiveWorkload();
    for (int i = 0; i < count; i++)
    {
        if (work <= servers[i]->getEffectiveCapacity() - servers[i]->getcurr_load())
        {
            if (best == -1 || loadPercent(servers[i]) < loadPercent(servers[best]))
                best = i;
        }
    }
    if (best == -1) return false;
    chosenIndex = best;
    return servers[best]->accept_req(work);
}

string LeastLoadedStrategy::getName() const { return "Least Loaded"; }

LoadBalancer::LoadBalancer()
    : servers(new EdgeServer*[2]), serverCount(0), serverCapacity(2),
      acceptedCount(0), rejectedCount(0),
      strategy(new RoundRobinStrategy()), history(50)
{
}

LoadBalancer::LoadBalancer(BalancingStrategy* s)
    : servers(new EdgeServer*[2]), serverCount(0), serverCapacity(2),
      acceptedCount(0), rejectedCount(0),
      strategy(s ? s : new RoundRobinStrategy()), history(50)
{
}

LoadBalancer::~LoadBalancer()
{
    for (int i = 0; i < serverCount; i++)
    {
        delete servers[i];
    }
    delete[] servers;
    delete strategy;
}

void LoadBalancer::growArray()
{
    int newCap = serverCapacity * 2;
    EdgeServer** bigger = new EdgeServer*[newCap];
    for (int i = 0; i < serverCount; i++)
    {
        bigger[i] = servers[i];
    }
    delete[] servers;
    servers = bigger;
    serverCapacity = newCap;
}

void LoadBalancer::addServer(int serverId, int capacity)
{
    addServer(new EdgeServer(serverId, capacity));
}

void LoadBalancer::addServer(EdgeServer* server)
{
    if (server == 0)
        throw InvalidServerConfigException("Cannot add a null server");

    for (int i = 0; i < serverCount; i++)
    {
        if (servers[i] == server)
            throw InvalidServerConfigException("Server already registered");
        if (servers[i]->getserver_ID() == server->getserver_ID())
        {
            delete server;
            throw InvalidServerConfigException("Duplicate server ID");
        }
    }

    try
    {
        if (serverCount == serverCapacity)
            growArray();
    }
    catch (...)
    {
        delete server;
        throw;
    }
    servers[serverCount++] = server;
}

bool LoadBalancer::assignRequest(const Request& req, int* assignedServerId)
{
    if (assignedServerId) *assignedServerId = -1;
    if (!req.isValid() || serverCount == 0)
    {
        rejectedCount++;
        return false;
    }

    int idx = -1;
    if (strategy->dispatch(req, servers, serverCount, idx))
    {
        acceptedCount++;
        int sid = servers[idx]->getserver_ID();
        history.push(sid);
        if (assignedServerId) *assignedServerId = sid;
        return true;
    }

    rejectedCount++;
    return false;
}

void LoadBalancer::assignRequestOrThrow(const Request& req, int* assignedServerId)
{
    try
    {
        req.validateOrThrow();
    }
    catch (const InvalidRequestException&)
    {
        rejectedCount++;
        throw;
    }

    if (serverCount == 0)
    {
        rejectedCount++;
        throw NoServersException();
    }
    if (!assignRequest(req, assignedServerId))
        throw ServerFullException();
}

LoadBalancer& LoadBalancer::setStrategy(BalancingStrategy* s)
{
    if (s != 0 && s != strategy)
    {
        delete strategy;
        strategy = s;
    }
    return *this;
}

string LoadBalancer::getStrategyName() const { return strategy->getName(); }

int LoadBalancer::getServerCount() const { return serverCount; }
int LoadBalancer::getAcceptedCount() const { return acceptedCount; }
int LoadBalancer::getRejectedCount() const { return rejectedCount; }

EdgeServer* LoadBalancer::getServer(int index) const
{
    if (index < 0 || index >= serverCount)
    {
        return 0;
    }
    return servers[index];
}

EdgeServer* LoadBalancer::operator[](int index) const
{
    return getServer(index);
}

double LoadBalancer::getOverallUtilization() const
{
    long long load = 0, cap = 0;
    for (int i = 0; i < serverCount; i++)
    {
        load += servers[i]->getcurr_load();
        cap += servers[i]->getEffectiveCapacity();
    }
    if (cap == 0) return 0.0;
    return 100.0 * static_cast<double>(load) / static_cast<double>(cap);
}

const BoundedHistory<int>& LoadBalancer::getHistory() const { return history; }

void LoadBalancer::displayServers() const
{
    for (int i = 0; i < serverCount; i++)
        servers[i]->display_status();
}

void LoadBalancer::report(ostream& os) const
{
    ios_base::fmtflags saved = os.flags();
    streamsize savedPrecision = os.precision();

    os << "Strategy: " << strategy->getName() << "\n";
    os << left << setw(10) << "Server" << setw(18) << "Type" << setw(10) << "Capacity"
       << setw(8) << "Load" << setw(10) << "Util(%)"
       << setw(10) << "Accepted" << "Rejected\n";
    os << string(76, '-') << "\n";
    for (int i = 0; i < serverCount; i++)
    {
        const EdgeServer* s = servers[i];
        os << left << setw(10) << s->getserver_ID()
           << setw(18) << s->getType()
           << setw(10) << s->getcapacity()
           << setw(8) << s->getcurr_load()
           << setw(10) << fixed << setprecision(1) << loadPercent(s)
           << setw(10) << s->getacc_req()
           << s->getrej_req() << "\n";
    }
    os << "Accepted: " << acceptedCount << "  Rejected: " << rejectedCount << "\n";

    os.flags(saved);
    os.precision(savedPrecision);
}

ostream& operator<<(ostream& os, const LoadBalancer& lb)
{
    os << "LoadBalancer[strategy=" << lb.strategy->getName()
       << ", servers=" << lb.serverCount
       << ", accepted=" << lb.acceptedCount
       << ", rejected=" << lb.rejectedCount << "]";
    return os;
}

PriorityLoadBalancer::PriorityLoadBalancer(double busyThreshold, int minPriorityWhenBusy)
    : LoadBalancer(), busyThreshold(busyThreshold),
      minPriorityWhenBusy(minPriorityWhenBusy), lowPriorityRejected(0), priorityEnabled(true)
{
}

PriorityLoadBalancer::~PriorityLoadBalancer()
{
}

bool PriorityLoadBalancer::assignRequest(const Request& req, int* assignedServerId)
{
    if (assignedServerId) *assignedServerId = -1;
    if (priorityEnabled && req.isValid() && serverCount > 0 &&
        getOverallUtilization() >= busyThreshold &&
        req.getPriority() < minPriorityWhenBusy)
    {
        rejectedCount++;
        lowPriorityRejected++;
        return false;
    }
    return LoadBalancer::assignRequest(req, assignedServerId);
}

void PriorityLoadBalancer::displayServers() const
{
    cout << "[Priority mode: threshold " << busyThreshold
         << "%, min priority " << minPriorityWhenBusy << "]\n";
    LoadBalancer::displayServers();
}

int PriorityLoadBalancer::getLowPriorityRejected() const { return lowPriorityRejected; }

void PriorityLoadBalancer::setPriorityEnabled(bool enabled) { priorityEnabled = enabled; }
bool PriorityLoadBalancer::isPriorityEnabled() const { return priorityEnabled; }
