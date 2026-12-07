#ifndef REQUEST_H
#define REQUEST_H

#include <iostream>
#include <string>
#include <stdexcept>

class Printable {
public:
    virtual ~Printable() {}
    virtual void print(std::ostream& os) const = 0;
};

class InvalidRequestException : public std::runtime_error {
private:
    int requestId;
public:
    InvalidRequestException(const std::string& msg, int id)
        : std::runtime_error(msg), requestId(id) {}
    int getRequestId() const noexcept { return requestId; }
};

template <typename T>
T clampValue(T value, T lo, T hi)
{
    return value < lo ? lo : (value > hi ? hi : value);
}

class Request : public Printable {
protected:
    int id;
    int workload;

private:
    static int nextId;
    static int totalCreated;
    static bool verbose;

public:
    static const int MIN_PRIORITY = 1;
    static const int MAX_PRIORITY = 5;

    Request();
    Request(int workload);
    Request(const Request& other);
    virtual ~Request();
    Request& operator=(const Request& other);

    int getId() const;
    int getWorkload() const;
    bool isValid() const;
    void display() const;
    static int getTotalCreated();

    virtual int getPriority() const;
    virtual int getEffectiveWorkload() const;
    virtual std::string getType() const;
    virtual Request* clone() const;
    virtual void print(std::ostream& os) const;

    void validateOrThrow() const;
    Request& setWorkload(int w);

    bool operator==(const Request& other) const;
    bool operator<(const Request& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Request& r);

    static void setVerbose(bool v);
    static bool isVerbose();
};

class PriorityRequest : public Request {
private:
    int priority;
public:
    PriorityRequest(int workload, int priority);
    PriorityRequest(const PriorityRequest& other);
    ~PriorityRequest();

    int getPriority() const override;
    std::string getType() const override;
    Request* clone() const override;
    void print(std::ostream& os) const override;
};

class BulkRequest : public Request {
private:
    int batchSize;
public:
    BulkRequest(int workload, int batchSize);
    BulkRequest(const BulkRequest& other);
    ~BulkRequest();

    int getBatchSize() const;
    int getEffectiveWorkload() const override;
    std::string getType() const override;
    Request* clone() const override;
    void print(std::ostream& os) const override;
};

#endif
