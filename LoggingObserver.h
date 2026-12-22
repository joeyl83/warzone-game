#ifndef LOGGINGOBSERVER_H
#define LOGGINGOBSERVER_H

#include <iosfwd>
#include <string>
#include <vector>

// Interface for objects that can describe an event in the game log.
class ILoggable {
public:
    ILoggable();
    ILoggable(const ILoggable& other);
    ILoggable& operator=(const ILoggable& other);
    virtual ~ILoggable();

    // Each loggable class must provide its own log message.
    virtual std::string stringToLog() = 0;

    friend std::ostream& operator<<(std::ostream& out, ILoggable& loggable);
};

// Abstract base class for objects that receive notifications.
class Observer {
public:
    Observer();
    Observer(const Observer& other);
    Observer& operator=(const Observer& other);
    virtual ~Observer();

    virtual void update(ILoggable* loggable) = 0;

    friend std::ostream& operator<<(std::ostream& out, const Observer& observer);
};

// Maintains a list of observers and notifies them when an event occurs.
class Subject {
private:
    // Non-owning pointers: Subject does not delete its observers.
    std::vector<Observer*> observers;

public:
    Subject();
    Subject(const Subject& other);
    Subject& operator=(const Subject& other);
    virtual ~Subject();

    void attach(Observer* observer);
    void detach(Observer* observer);
    void notify(ILoggable* loggable);

    friend std::ostream& operator<<(std::ostream& out, const Subject& subject);
};

// Observer that appends event descriptions to gamelog.txt.
class LogObserver : public Observer {
public:
    LogObserver();
    LogObserver(const LogObserver& other);
    LogObserver& operator=(const LogObserver& other);
    ~LogObserver() override;

    void update(ILoggable* loggable) override;

    friend std::ostream& operator<<(std::ostream& out, const LogObserver& observer);
};

#endif // LOGGINGOBSERVER_H
