#ifndef LOAD_METRICS_H
#define LOAD_METRICS_H

#include "loadbalancer.h"
#include <string>

class BaseMetrics {
public:
    virtual ~BaseMetrics() = default;

    virtual void calculateMetrics(const LoadBalancer& lb) = 0;
    virtual double getOverallUtilization() const = 0;
    virtual std::string summary() const;
};

class metrics : public BaseMetrics {
private:
    int totalAcceptedRequests;
    int totalRejectedRequests;
    double overallUtilization;

public:
    metrics(int accept = 0, int reject = 0, double utilization = 0.0);

    void calculateMetrics(const LoadBalancer& lb) override;

    EdgeServer* findMostLoadedServer(const LoadBalancer& lb) const;
    EdgeServer* findLeastLoadedServer(const LoadBalancer& lb) const;

    double getOverallUtilization() const override;
    int getAcceptedRequests() const;
    int getRejectedRequests() const;
    std::string summary() const override;

    bool operator==(const metrics& other) const;
    bool operator>(const metrics& other) const;
    metrics operator+(const metrics& other) const;
};

// Simple bounded collection: uses an array, not STL containers.
template <typename T>
class MetricWindow {
private:
    BoundedHistory<T> samples;
public:
    MetricWindow() : samples(50) {}
    void addSample(const T& sample) { samples.push(sample); }
    T latest() const {
        if (samples.size() == 0) return T();
        return samples[samples.size() - 1];
    }
    T aggregateSum() const {
        if (samples.size() == 0) return T();
        T total = samples[0];
        for (int i = 1; i < samples.size(); i++) total = total + samples[i];
        return total;
    }
    int size() const { return samples.size(); }
    bool empty() const { return samples.size() == 0; }
};

#endif
