#ifndef NONCOPYABLE_H
#define NONCOPYABLE_H

class noncopable {
protected:
    noncopable() = default;
    ~noncopable() = default;
private:
    noncopable(const noncopable&) = delete;
    noncopable& operator=(const noncopable&) = delete;
};

#endif // NONCOPYABLE_H
