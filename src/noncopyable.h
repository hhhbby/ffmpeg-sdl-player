#ifndef NONCOPYABLE_H
#define NONCOPYABLE_H

class noncopyable {
protected:
    noncopyable() = default;
    ~noncopyable() = default;
private:
    noncopyable(const noncopyable&) = delete;
    noncopyable& operator=(const noncopyable&) = delete;
};

// This class will be inherited with the private modifier.
// because we don't want to see code like this: noncopable* base = new XXX;

#endif // NONCOPYABLE_H
