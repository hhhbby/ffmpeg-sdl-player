#include "queue/packetqueue.h"

PacketQueue::PacketQueue(size_t capacity):capacity_(capacity)
{
    if (capacity_ == 0)
        capacity_ = 1;
}

PacketQueue::~PacketQueue()
{
    clear();
}

int PacketQueue::push(AVPacket *pkt)
{
    AVPacket* newPkt = av_packet_alloc();
    if (!newPkt)
        return AVERROR(ENOMEM);
    {
        unique_lock<mutex> lock(mutex_);
        while (pkts_.size() >= capacity_ && !aborted_ && !finished_)
        {
            notFull_.wait(lock);
        }
        if (finished_ || aborted_)
        {
            av_packet_free(&newPkt);
            return aborted_ ? AVERROR_EXIT : AVERROR_EOF;
        }
        // 先 push_back() 可以保证它失败时，源 Packet 的所有权仍然保留。
        pkts_.push_back(newPkt);
        av_packet_move_ref(newPkt, pkt);
    }
    notEmpty_.notify_one();
    return 0;
}

int PacketQueue::tryPop(AVPacket *pkt)
{
    return popImpl(pkt, false);
}

int PacketQueue::pop(AVPacket *pkt)
{
    return popImpl(pkt, true);
}

int PacketQueue::popImpl(AVPacket *pkt, bool block)
{
    AVPacket *pkt1 = nullptr;
    {
        // get and remove should be atomic
        unique_lock<mutex> lock(mutex_);
        if (block)
        {
            notEmpty_.wait(lock, [this](){
                return !pkts_.empty() || aborted_ || finished_;
            });
        }
        if (aborted_)
            return AVERROR_EXIT;
        if (pkts_.empty())
            return finished_ ? AVERROR_EOF : AVERROR(EAGAIN);
        pkt1 = pkts_.front();
        pkts_.pop_front();
    }
    av_packet_move_ref(pkt, pkt1);
    av_packet_free(&pkt1);      // easy to forget free this pkt
    notFull_.notify_one();
    return 0;
}

void PacketQueue::clear()
{
    // handle wait
    {
        lock_guard<mutex> lock(mutex_);
        for (auto pkt : pkts_)
        {
            av_packet_free(&pkt);
        }
        pkts_.clear();
    }
    notFull_.notify_all();
}

void PacketQueue::abort()
{
    {
        unique_lock<mutex> lock(mutex_);
        aborted_ = true;
    }
    notEmpty_.notify_all();
    notFull_.notify_all();
}

void PacketQueue::finish()
{
    {
        unique_lock<mutex> lock(mutex_);
        finished_ = true;
    }
    notEmpty_.notify_all();
    notFull_.notify_all();
}

bool PacketQueue::empty() const
{
    lock_guard<mutex> lock(mutex_);
    return pkts_.empty();
}

bool PacketQueue::full() const
{
    lock_guard<mutex> lock(mutex_);
    return pkts_.size() >= capacity_;
}

size_t PacketQueue::size() const
{
    lock_guard<mutex> lock(mutex_);
    return pkts_.size();
}

bool PacketQueue::finished() const
{
    unique_lock<mutex> lock(mutex_);
    return finished_;
}
