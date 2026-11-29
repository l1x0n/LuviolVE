#include <luviolVE/videoDecoder.hpp>
#include <stdexcept>
#include <SDL3/SDL_messagebox.h>

namespace lvlve
{

VideoDecoder::VideoDecoder(const AVStream* stream,
    std::unique_ptr<PacketRingBuffer>& newVideoBuffer)
    : videoStream(stream),
      videoBuffer(newVideoBuffer),
      packet(nullptr),
      frame(av_frame_alloc())
{   
    const AVCodec* codec = avcodec_find_decoder(videoStream->codecpar->codec_id);
    if (!codec)
        return;
    codecContext = avcodec_alloc_context3(codec);
    int ret = avcodec_parameters_to_context(codecContext, videoStream->codecpar);
    if (ret < 0)
        return;
    codecContext->thread_count = 0;
    ret = avcodec_open2(codecContext, codec, nullptr);
    if (ret < 0)
        return;
    if (!frame || !packet)
        return;
    isFlushing = false;
}

VideoDecoder::~VideoDecoder()
{
    av_frame_free(&frame);
    avcodec_free_context(&codecContext);
}

VDECODER_RET VideoDecoder::getNextFrame(bool fileEnded, AVFrame*& desFrame) 
{
    while (true)
    {   
        int ret = avcodec_receive_frame(codecContext, frame);
        if (ret == 0)
        {
            if (targetTS != AV_NOPTS_VALUE)
            {           
                int64_t ts = frame->best_effort_timestamp;
                if (ts != AV_NOPTS_VALUE && ts < targetTS)
                    continue;
                targetTS = AV_NOPTS_VALUE;
                desFrame = frame;
                return VDECODER_RET::SUCCESSFULLY;
            }
            desFrame = frame;
            return VDECODER_RET::SUCCESSFULLY;
        } 
        if (ret == AVERROR_EOF)
            {
                desFrame = nullptr;
                return VDECODER_RET::END_OF_FILE;
            }   
        if (ret != AVERROR(EAGAIN))
                return VDECODER_RET::OTHER_ERRORS;   

        if (!packet)
        {
            if (!videoBuffer->tryRead(packet))
            {
                if (fileEnded)
                {   
                    if (!isFlushing)
                    {
                        avcodec_send_packet(codecContext, nullptr);
                        isFlushing = true;
                    }
                    continue;
                }
                return VDECODER_RET::BUFFER_IS_EMPTY;
            }
        }

        ret = avcodec_send_packet(codecContext, packet.get());
        if (ret == 0)
            packet = nullptr;  
        else if (ret != AVERROR(EAGAIN))
        {
            packet = nullptr;
            return VDECODER_RET::OTHER_ERRORS;
        }                 
    }
}

void VideoDecoder::setTargetTS(int64_t ts)
{
    targetTS = av_rescale_q(ts, AV_TIME_BASE_Q, videoStream->time_base);
    avcodec_flush_buffers(codecContext);
    isFlushing = false;
    packet = nullptr;
    av_frame_unref(frame);
}

}