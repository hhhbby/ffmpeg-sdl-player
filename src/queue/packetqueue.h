#ifndef PACKETQUEUE_H
#define PACKETQUEUE_H

extern "C" {
#include <libavformat/avformat.h>
}
#include <deque>
using std::deque;
#include <mutex>
using std::mutex;
using std::unique_lock;
using std::lock_guard;
#include <condition_variable>
using std::condition_variable;

#include "noncopyable.h"

class PacketQueue:noncopyable
{
public:
    explicit PacketQueue(size_t capacity);
    ~PacketQueue();

    int push(AVPacket *pkt);
    int tryPop(AVPacket *pkt);
    int pop(AVPacket *pkt);
    int popImpl(AVPacket *pkt, bool block);

    void clear();
    void abort();
    void finish();

    bool empty() const;
    bool full() const;
    size_t size() const;
    bool finished() const;

private:
    size_t capacity_;
    deque<AVPacket*> pkts_;

    mutable mutex mutex_;   // modify in const member function
    condition_variable notFull_;
    condition_variable notEmpty_;

    bool finished_ = false;
    bool aborted_ = false;
};

#endif // PACKETQUEUE_H
