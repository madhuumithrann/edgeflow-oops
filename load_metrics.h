#ifndef LOAD_METRICS_H
#define LOAD_METRICS_H

#include "loadbalancer.h"
#include <string>
#include <vector>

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

template <typename T>
class MetricWindow {
private:
    std::vector<T> samples;

public:
    void addSample(const T& sample);
    T latest() const;
    T aggregateSum() const;
    size_t size() const;
    bool empty() const;
};

template <typename T>
void MetricWindow<T>::addSample(const T& sample) {
    samples.push_back(sample);
}

template <typename T>
T MetricWindow<T>::latest() const {
    if (samples.empty()) {
        return T();
    }
    return samples.back();
}

template <typename T>
T MetricWindow<T>::aggregateSum() const {
    if (samples.empty()) {
        return T();
    }
    T total = samples[0];
    for (size_t i = 1; i < samples.size(); ++i) {
        total = total + samples[i];
    }
    return total;
}

template <typename T>
size_t MetricWindow<T>::size() const {
    return samples.size();
}

template <typename T>
bool MetricWindow<T>::empty() const {
    return samples.empty();
}

#endif
