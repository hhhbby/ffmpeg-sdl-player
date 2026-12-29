#include "queue/framequeue.h"

FrameQueue::FrameQueue(size_t capacity):capacity_(capacity)
{
}

FrameQueue::~FrameQueue()
{

}

int FrameQueue::size()
{
    return frames_.size();
}

bool FrameQueue::push(const AVFrame *f)
{
//    if (full())
//        return false;
    frames_.push_back(av_frame_clone(f));
    return true;
}

const AVFrame *FrameQueue::front() const
{
    if (empty())
        return nullptr;
    return frames_.front();
}

bool FrameQueue::pop()
{
    if (empty())
        return false;
    av_frame_free(&frames_.front());
    frames_.pop_front();
    return true;
}

bool FrameQueue::full() const
{
    return frames_.size() >= capacity_;
}

bool FrameQueue::empty() const
{
    return frames_.empty();
}

void FrameQueue::clear()
{
    frames_.clear();
}
