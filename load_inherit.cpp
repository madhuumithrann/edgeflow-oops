#include<iostream>
#include"load_inherit.h"

std::string BaseMetrics::summary() const
{
    return "BaseMetrics report";
}

metrics::metrics(int accept, int reject, double utilization)
    : totalAcceptedRequests(accept),
      totalRejectedRequests(reject),
      overallUtilization(utilization)
{
    if (totalAcceptedRequests < 0) {
        std::cout << "Warning: Accepted requests cannot be negative. Setting to 0.\n";
        totalAcceptedRequests = 0;
    }
    if (totalRejectedRequests < 0) {
        std::cout << "Warning: Rejected requests cannot be negative. Setting to 0.\n";
        totalRejectedRequests = 0;
    }
    if (overallUtilization < 0.0) {
        std::cout << "Warning: Utilization cannot be negative. Setting to 0.\n";
        overallUtilization = 0.0;
    }
}

void metrics::calculateMetrics(const LoadBalancer& lb)
{
    double totalCapacity = 0;
    double totalLoad = 0;

    if (lb.getServerCount() <= 0) {
        std::cout << "Error: No servers available to calculate metrics.\n";
        overallUtilization = 0;
        return;
    }

    for (int i = 0; i < lb.getServerCount(); i++) {
        EdgeServer* server = lb.getServer(i);
        if (server == nullptr) {
            std::cout << "Warning: Null server encountered at index " << i << ". Skipping.\n";
            continue;
        }
        totalCapacity += server->getcapacity();
        totalLoad += server->getcurr_load();
    }

    if (totalCapacity > 0)
        overallUtilization = totalLoad / totalCapacity * 100.0;
    else
        overallUtilization = 0;
}

EdgeServer* metrics::findMostLoadedServer(const LoadBalancer& lb) const
{
    if (lb.getServerCount() <= 0) {
        std::cout << "Error: No servers available to find most loaded server.\n";
        return nullptr;
    }

    EdgeServer* best = nullptr;

    for (int i = 0; i < lb.getServerCount(); i++) {
        EdgeServer* server = lb.getServer(i);
        if (server == nullptr) {
            continue;
        }
        if (best == nullptr || server->getUtilization() > best->getUtilization()) {
            best = server;
        }
    }

    if (best == nullptr) {
        std::cout << "Error: All server entries are null.\n";
    }

    return best;
}

EdgeServer* metrics::findLeastLoadedServer(const LoadBalancer& lb) const
{
    if (lb.getServerCount() <= 0) {
        std::cout << "Error: No servers available to find least loaded server.\n";
        return nullptr;
    }

    EdgeServer* best = nullptr;

    for (int i = 0; i < lb.getServerCount(); i++) {
        EdgeServer* server = lb.getServer(i);
        if (server == nullptr) {
            continue;
        }
        if (best == nullptr || server->getUtilization() < best->getUtilization()) {
            best = server;
        }
    }

    if (best == nullptr) {
        std::cout << "Error: All server entries are null.\n";
    }

    return best;
}

double metrics::getOverallUtilization() const
{
    return overallUtilization;
}

int metrics::getAcceptedRequests() const
{
    return totalAcceptedRequests;
}

int metrics::getRejectedRequests() const
{
    return totalRejectedRequests;
}

std::string metrics::summary() const
{
    return "Accepted: " + std::to_string(totalAcceptedRequests) +
           ", Rejected: " + std::to_string(totalRejectedRequests) +
           ", Utilization: " + std::to_string(overallUtilization);
}

bool metrics::operator==(const metrics& other) const
{
    return overallUtilization == other.overallUtilization;
}

bool metrics::operator>(const metrics& other) const
{
    return overallUtilization > other.overallUtilization;
}

metrics metrics::operator+(const metrics& other) const
{
    return metrics(
        totalAcceptedRequests + other.totalAcceptedRequests,
        totalRejectedRequests + other.totalRejectedRequests,
        (overallUtilization + other.overallUtilization) / 2.0
    );
}