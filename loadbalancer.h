#ifndef LOADBALANCER_H
#define LOADBALANCER_H

#include <iostream>
#include <string>
#include <stdexcept>
#include "edgeserver.h"
#include "request.h"

class LoadBalancerException : public EdgeFlowException {
public:
    explicit LoadBalancerException(const std::string& msg) : EdgeFlowException(msg) {}
};

class NoServersException : public LoadBalancerException {
public:
    NoServersException() : LoadBalancerException("No edge servers registered") {}
};

class ServerFullException : public LoadBalancerException {
public:
    ServerFullException() : LoadBalancerException("All edge servers are at capacity") {}
};

template <typename T>
class BoundedHistory {
private:
    T* data;
    int capacity;
    int count;
    int head;
public:
    explicit BoundedHistory(int cap = 50)
        : data(new T[cap > 0 ? cap : 1]), capacity(cap > 0 ? cap : 1), count(0), head(0) {}
    ~BoundedHistory() { delete[] data; }
    BoundedHistory(const BoundedHistory&) = delete;
    BoundedHistory& operator=(const BoundedHistory&) = delete;

    void push(const T& value)
    {
        data[head] = value;
        head = (head + 1) % capacity;
        if (count < capacity) count++;
    }
    int size() const { return count; }

    const T& operator[](int i) const
    {
        if (i < 0 || i >= count) throw std::out_of_range("BoundedHistory index out of range");
        int start = (head - count + capacity) % capacity;
        return data[(start + i) % capacity];
    }
};

class BalancingStrategy {
public:
    virtual ~BalancingStrategy() {}
    virtual bool dispatch(const Request& req, EdgeServer** servers,
                          int count, int& chosenIndex) = 0;
    virtual std::string getName() const = 0;
};

class RoundRobinStrategy : public BalancingStrategy {
private:
    int nextIndex;
public:
    RoundRobinStrategy();
    bool dispatch(const Request& req, EdgeServer** servers, int count, int& chosenIndex) override;
    std::string getName() const override;
};

class LeastLoadedStrategy : public BalancingStrategy {
public:
    bool dispatch(const Request& req, EdgeServer** servers, int count, int& chosenIndex) override;
    std::string getName() const override;
};

class LoadBalancer {
protected:
    EdgeServer** servers;
    int serverCount;
    int serverCapacity;
    int acceptedCount;
    int rejectedCount;
    BalancingStrategy* strategy;
    BoundedHistory<int> history;

    void growArray();

public:
    LoadBalancer();
    explicit LoadBalancer(BalancingStrategy* s);
    virtual ~LoadBalancer();
    LoadBalancer(const LoadBalancer&) = delete;
    LoadBalancer& operator=(const LoadBalancer&) = delete;

    void addServer(int serverId, int capacity);
    void addServer(EdgeServer* server);
    virtual bool assignRequest(const Request& req, int* assignedServerId = 0);
    int getServerCount() const;
    int getAcceptedCount() const;
    int getRejectedCount() const;
    EdgeServer* getServer(int index) const;
    virtual void displayServers() const;

    LoadBalancer& setStrategy(BalancingStrategy* s);
    std::string getStrategyName() const;
    void assignRequestOrThrow(const Request& req, int* assignedServerId = 0);
    double getOverallUtilization() const;
    const BoundedHistory<int>& getHistory() const;
    void report(std::ostream& os) const;

    EdgeServer* operator[](int index) const;
    friend std::ostream& operator<<(std::ostream& os, const LoadBalancer& lb);
};

class PriorityLoadBalancer : public LoadBalancer {
private:
    double busyThreshold;
    int minPriorityWhenBusy;
    int lowPriorityRejected;
public:
    explicit PriorityLoadBalancer(double busyThreshold = 80.0, int minPriorityWhenBusy = 3);
    ~PriorityLoadBalancer();

    bool assignRequest(const Request& req, int* assignedServerId = 0) override;
    void displayServers() const override;
    int getLowPriorityRejected() const;
};

#endif
