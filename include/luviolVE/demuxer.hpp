#pragma once

#include <luviolVE/packet.hpp>
#include <string>

extern "C"
{
#include <libavformat/avformat.h>
}

namespace lvlve
{

enum class DEMUX_RET
{
    FILE_NOT_FOUND,
    END_OF_FILE,
    OTHER_ERRORS,
    BUFFER_IS_FULL,
    SUCCESSFULLY,
    DEFAULT
};

class Demuxer
{
public:
    Demuxer(const std::string& path,
        std::unique_ptr<PacketRingBuffer>& videoBuffer,
        std::unique_ptr<PacketRingBuffer>& audioBuffer);
    ~Demuxer();
    Demuxer(const Demuxer&) = delete;
    Demuxer& operator=(const Demuxer&) = delete;
    
    DEMUX_RET readNextPacket();
    void seekFile(int64_t targetTS);

    int64_t getDurationMedia() const { return formatContext->duration; }
    bool hasVideo() const { return videoStreamIdx >= 0; }
    bool hasAudio() const { return audioStreamIdx >= 0; }
    AVStream* getVideoStream() const;
    AVRational getVideoTimeBase() const { return getVideoStream()->time_base; }
    AVStream* getAudioStream() const;    

private:
    AVFormatContext* formatContext = nullptr;
    std::unique_ptr<PacketRingBuffer>& videoBuffer;
    std::unique_ptr<PacketRingBuffer>& audioBuffer;
    PacketPtr packet;
    int videoStreamIdx = -1;
    int audioStreamIdx = -1;
};

}