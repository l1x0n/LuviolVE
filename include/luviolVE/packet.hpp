#pragma once

#include <vector>
#include <memory>
#include <utility>

extern "C"
{
#include <libavcodec/packet.h>
}

namespace lvlve
{

static constexpr size_t kMaxVideoPacketBytes = 8 * 1024 * 1024;
static constexpr size_t kMaxAudioPacketBytes = 1 * 1024 * 1024;
static constexpr size_t kVideoPacketCapacity = 512;
static constexpr size_t kAudioPacketCapacity = 1024;

struct PacketDeleter
{
    void operator()(AVPacket* packet) const
    {
        av_packet_free(&packet);
    }
};

using PacketPtr = std::unique_ptr<AVPacket, PacketDeleter>; 

class PacketRingBuffer
{   
public:
    PacketRingBuffer(size_t capacity, size_t maxBytes)
        : buffer(std::vector<PacketPtr>(capacity)),
          maxBytes(maxBytes)
    {}

    bool tryWrite(PacketPtr packet)
    {
        if (bufferIsFull())
            return false;
        currentBytes += packet->size;
        buffer[writeIdx] = std::move(packet);
        writeIdx = (writeIdx + 1) % buffer.size();
        ++count;
        return true;
    }

    bool tryRead(PacketPtr& outPacket)
    {
        if (count == 0)
            return false;
        outPacket = std::move(buffer[readIdx]);
        currentBytes -= outPacket->size;
        readIdx = (readIdx + 1) % buffer.size();
        --count;
        return true;
    }

    void clear()
    {
        while(count > 0)
        {
            buffer[readIdx].reset();
            readIdx = (readIdx + 1) % buffer.size();
            --count; 
        }
        currentBytes = 0;
    }

private:
    bool bufferIsFull() const
    {
        return currentBytes >= maxBytes || 
               count == buffer.size();
    }

    std::vector<PacketPtr> buffer;
    size_t maxBytes = 0;
    size_t currentBytes = 0;
    size_t readIdx = 0;
    size_t writeIdx = 0;
    size_t count = 0;
};

}