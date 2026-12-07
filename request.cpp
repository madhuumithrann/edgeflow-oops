#include <iostream>
#include "request.h"
using namespace std;

int Request::nextId = 1;
int Request::totalCreated = 0;
bool Request::verbose = true;

Request::Request() : id(nextId++), workload(0)
{
    totalCreated++;
}

Request::Request(int workload) : id(nextId++), workload(workload)
{
    totalCreated++;
}

Request::Request(const Request& other) : id(other.id), workload(other.workload)
{
}

Request::~Request()
{
    if (verbose)
        cout << "Request #" << id << " destroyed.\n";
}

Request& Request::operator=(const Request& other)
{
    if (this != &other)
    {
        id = other.id;
        workload = other.workload;
    }
    return *this;
}

int Request::getId() const { return id; }
int Request::getWorkload() const { return workload; }
bool Request::isValid() const { return workload > 0; }

void Request::display() const
{
    print(cout);
}

int Request::getTotalCreated() { return totalCreated; }

int Request::getPriority() const { return MIN_PRIORITY; }
int Request::getEffectiveWorkload() const { return workload; }
string Request::getType() const { return "Request"; }
Request* Request::clone() const { return new Request(*this); }

void Request::print(ostream& os) const
{
    os << "Request #" << id << " (workload: " << workload << ")";
}

void Request::validateOrThrow() const
{
    if (!isValid())
        throw InvalidRequestException("Request #" + to_string(id) + " has invalid workload", id);
}

Request& Request::setWorkload(int w)
{
    this->workload = w;
    return *this;
}

bool Request::operator==(const Request& other) const
{
    return id == other.id;
}

bool Request::operator<(const Request& other) const
{
    if (getPriority() != other.getPriority())
        return getPriority() < other.getPriority();
    return getEffectiveWorkload() < other.getEffectiveWorkload();
}

ostream& operator<<(ostream& os, const Request& r)
{
    r.print(os);
    return os;
}

void Request::setVerbose(bool v) { verbose = v; }
bool Request::isVerbose() { return verbose; }

PriorityRequest::PriorityRequest(int workload, int priority)
    : Request(workload),
      priority(clampValue(priority, MIN_PRIORITY, MAX_PRIORITY))
{
}

PriorityRequest::PriorityRequest(const PriorityRequest& other)
    : Request(other), priority(other.priority)
{
}

PriorityRequest::~PriorityRequest()
{
    if (isVerbose())
        cout << "PriorityRequest #" << id << " destroyed (derived part).\n";
}

int PriorityRequest::getPriority() const { return priority; }
string PriorityRequest::getType() const { return "PriorityRequest"; }
Request* PriorityRequest::clone() const { return new PriorityRequest(*this); }

void PriorityRequest::print(ostream& os) const
{
    os << "PriorityRequest #" << id << " (workload: " << workload
       << ", priority: " << priority << ")";
}

// ======================= BulkRequest =======================
BulkRequest::BulkRequest(int workload, int batchSize)
    : Request(workload), batchSize(batchSize < 1 ? 1 : batchSize)
{
}

BulkRequest::BulkRequest(const BulkRequest& other)
    : Request(other), batchSize(other.batchSize)
{
}

BulkRequest::~BulkRequest()
{
    if (isVerbose())
        cout << "BulkRequest #" << id << " destroyed (derived part).\n";
}

int BulkRequest::getBatchSize() const { return batchSize; }
int BulkRequest::getEffectiveWorkload() const { return workload * batchSize; }
string BulkRequest::getType() const { return "BulkRequest"; }
Request* BulkRequest::clone() const { return new BulkRequest(*this); }

void BulkRequest::print(ostream& os) const
{
    os << "BulkRequest #" << id << " (workload: " << workload
       << " x " << batchSize << ")";
}
