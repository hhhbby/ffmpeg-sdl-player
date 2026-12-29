#ifndef FRAMEQUEUE_H
#define FRAMEQUEUE_H

extern "C" {
#include <libavutil/frame.h>
}
#include <deque>
using std::deque;

class FrameQueue
{
public:
    explicit FrameQueue(size_t capacity = 5);
    ~FrameQueue();
    int size();
    bool push(const AVFrame *f);
    const AVFrame* front() const;
    bool pop();
    bool full() const;
    bool empty() const;
    void clear();
private:
    const size_t capacity_;
    deque<AVFrame*> frames_;
};

#endif // FRAMEQUEUE_H
