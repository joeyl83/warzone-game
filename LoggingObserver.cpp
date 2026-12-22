
#include "LoggingObserver.h"

#include <algorithm>
#include <fstream>
#include <ostream>

// --------------------------------------------------
// ILoggable
// --------------------------------------------------

ILoggable::ILoggable() = default;

ILoggable::ILoggable(const ILoggable& other) {
    (void)other;
}

ILoggable& ILoggable::operator=(const ILoggable& other) {
    (void)other;
    return *this;
}

ILoggable::~ILoggable() = default;

std::ostream& operator<<(std::ostream& out, ILoggable& loggable) {
    out << loggable.stringToLog();
    return out;
}

// --------------------------------------------------
// Observer
// --------------------------------------------------

Observer::Observer() = default;

Observer::Observer(const Observer& other) {
    (void)other;
}

Observer& Observer::operator=(const Observer& other) {
    (void)other;
    return *this;
}

Observer::~Observer() = default;

std::ostream& operator<<(std::ostream& out, const Observer& observer) {
    (void)observer;
    out << "Observer";
    return out;
}

// --------------------------------------------------
// Subject
// --------------------------------------------------

Subject::Subject() = default;

Subject::Subject(const Subject& other)
    : observers(other.observers) {
    // Copy observer pointers, not the objects.
}

Subject& Subject::operator=(const Subject& other) {
    if (this != &other) {
        observers = other.observers;
    }
    return *this;
}

Subject::~Subject() = default;

// Register an observer.
void Subject::attach(Observer* observer) {
    if (observer == nullptr) {
        return;
    }

    if (std::find(observers.begin(), observers.end(), observer)
        == observers.end()) {
        observers.push_back(observer);
    }
}

// Remove an observer without deleting it.
void Subject::detach(Observer* observer) {
    observers.erase(
        std::remove(observers.begin(), observers.end(), observer),
        observers.end()
    );
}

// Notify all registered observers.
void Subject::notify(ILoggable* loggable) {
    if (loggable == nullptr) {
        return;
    }

    for (Observer* observer : observers) {
        if (observer != nullptr) {
            observer->update(loggable);
        }
    }
}

std::ostream& operator<<(std::ostream& out, const Subject& subject) {
    out << "Subject has "
        << subject.observers.size()
        << " observers";
    return out;
}

// --------------------------------------------------
// LogObserver
// --------------------------------------------------

LogObserver::LogObserver() = default;

LogObserver::LogObserver(const LogObserver& other)
    : Observer(other) {
}

LogObserver& LogObserver::operator=(const LogObserver& other) {
    if (this != &other) {
        Observer::operator=(other);
    }
    return *this;
}

LogObserver::~LogObserver() = default;

// Write the log message to gamelog.txt.
void LogObserver::update(ILoggable* loggable) {
    if (loggable == nullptr) {
        return;
    }

    std::ofstream file("gamelog.txt", std::ios::app);

    if (file.is_open()) {
        file << loggable->stringToLog() << std::endl;
    }
}

std::ostream& operator<<(std::ostream& out, const LogObserver& observer) {
    (void)observer;
    out << "LogObserver";
    return out;
}
