#pragma once

#include <luviolVE/packet.hpp>
#include <string>

extern "C"
{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
}

namespace lvlve
{

enum class VDECODER_RET
{
    END_OF_FILE,
    OTHER_ERRORS,
    BUFFER_IS_EMPTY,
    SUCCESSFULLY,
    DEFAULT
};


class VideoDecoder
{
public:
    VideoDecoder(const AVStream* stream,
        std::unique_ptr<PacketRingBuffer>& newVideoBuffer);
    ~VideoDecoder();
    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;
    
    VDECODER_RET getNextFrame(bool fileEnded, AVFrame*& desFrame);
    void setTargetTS(int64_t ts);
    int getVideoWidth() const { return codecContext->width; }
    int getVideoHeight() const { return codecContext->height; }
    
private:
    AVCodecContext* codecContext = nullptr;
    const AVStream* videoStream = nullptr;
    std::unique_ptr<PacketRingBuffer>& videoBuffer;
    PacketPtr packet;
    AVFrame* frame = nullptr;
    int64_t targetTS = AV_NOPTS_VALUE;
    bool isFlushing = false;
};

}