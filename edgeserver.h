#ifndef EDGESERVER_H
#define EDGESERVER_H

#include <iostream>
#include <string>
#include <vector>
#include <exception>

class EdgeFlowException : public std::exception {
protected:
    std::string message;

public:
    explicit EdgeFlowException(const std::string& msg) : message(msg) {}

    const char* what() const noexcept override {
        return message.c_str();
    }
};

class InvalidServerConfigException : public EdgeFlowException {
public:
    explicit InvalidServerConfigException(const std::string& m)
        : EdgeFlowException("Invalid server config: " + m) {}
};

class InvalidWorkloadException : public EdgeFlowException {
public:
    explicit InvalidWorkloadException(const std::string& m)
        : EdgeFlowException("Invalid workload: " + m) {}
};

class CapacityExceededException : public EdgeFlowException {
public:
    explicit CapacityExceededException(const std::string& m)
        : EdgeFlowException("Capacity exceeded: " + m) {}
};

class EmptyDataException : public EdgeFlowException {
public:
    explicit EmptyDataException(const std::string& m)
        : EdgeFlowException("No data: " + m) {}
};

template <typename T>
class StatTracker {
private:
    std::vector<T> values;

public:
    void add(const T& v) {
        this->values.push_back(v);
    }

    int count() const {
        return static_cast<int>(this->values.size());
    }

    T getMax() const {
        if (this->values.empty())
            throw EmptyDataException("StatTracker is empty");

        T best = this->values[0];

        for (size_t i = 1; i < this->values.size(); i++) {
            if (this->values[i] > best)
                best = this->values[i];
        }

        return best;
    }

    T getMin() const {
        if (this->values.empty())
            throw EmptyDataException("StatTracker is empty");

        T best = this->values[0];

        for (size_t i = 1; i < this->values.size(); i++) {
            if (this->values[i] < best)
                best = this->values[i];
        }

        return best;
    }

    double getAverage() const {
        if (this->values.empty())
            throw EmptyDataException("StatTracker is empty");

        double sum = 0;

        for (size_t i = 0; i < this->values.size(); i++)
            sum += this->values[i];

        return sum / this->values.size();
    }
};

class Loggable {
public:
    virtual ~Loggable() {}

    virtual std::string summary() const = 0;
};

class EdgeServer : public Loggable {
protected:
    int server_ID;
    int capacity;
    int curr_load;
    int acc_req;
    int rej_req;

    StatTracker<double> utilHistory;

    static int totalServers;

public:
    EdgeServer();
    EdgeServer(int ID, int cap);
    EdgeServer(const EdgeServer& other);

    virtual ~EdgeServer();

    virtual bool accept_req(int workload);

    bool accept_req(int workload, bool strict);

    void accept_req_strict(int workload);

    virtual void release_req(int workload);
    void release_req();

    virtual int getEffectiveCapacity() const;
    virtual std::string getType() const;
    virtual void display_status() const;

    std::string summary() const override;

    // Getters
    int getserver_ID() const;
    int getcapacity() const;
    int getcurr_load() const;
    int getacc_req() const;
    int getrej_req() const;

    double getUtilization() const;

    const StatTracker<double>& getHistory() const;

    static int getTotalServers();
    EdgeServer& resetServer();

    bool operator>(const EdgeServer& other) const;
    bool operator==(const EdgeServer& other) const;

    friend std::ostream& operator<<(std::ostream& os,
                                    const EdgeServer& s);
};

class HighPerformanceServer : public EdgeServer {
private:
    int burst_count;

public:
    HighPerformanceServer(int ID, int cap);
    ~HighPerformanceServer() override;

    using EdgeServer::accept_req;

    bool accept_req(int workload) override;

    int getEffectiveCapacity() const override;
    std::string getType() const override;
    void display_status() const override;

    int getBurstCount() const;
};

class LowPowerServer : public EdgeServer {
public:
    LowPowerServer(int ID, int cap);
    ~LowPowerServer() override;

    int getEffectiveCapacity() const override;
    std::string getType() const override;
};

template <typename T>
T* maxByUtilization(T* arr[], int n) {
    if (n <= 0)
        throw EmptyDataException("No servers to compare");

    T* best = arr[0];

    for (int i = 1; i < n; i++) {
        if (*arr[i] > *best)
            best = arr[i];
    }

    return best;
}

#endif

