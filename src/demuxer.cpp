#include <luviolVE/demuxer.hpp>

namespace lvlve
{

Demuxer::Demuxer(const std::string& path,
    std::unique_ptr<PacketRingBuffer>& newVideoBuffer,
    std::unique_ptr<PacketRingBuffer>& newAudioBuffer)
    : videoBuffer(newVideoBuffer),
      audioBuffer(newAudioBuffer),
      packet(av_packet_alloc())
{
    if (avformat_open_input(&formatContext, path.c_str() , nullptr, nullptr) < 0)
       return;

    if (avformat_find_stream_info(formatContext, nullptr) < 0)
        return;

    if (!packet)
        return;

    videoStreamIdx = av_find_best_stream(formatContext, AVMEDIA_TYPE_VIDEO, -1,
         -1, nullptr, 0);
    audioStreamIdx = av_find_best_stream(formatContext, AVMEDIA_TYPE_AUDIO, -1,
        -1, nullptr, 0);    
}

Demuxer::~Demuxer()
{
    avformat_close_input(&formatContext);
}

DEMUX_RET Demuxer::readNextPacket()
{
    if (!formatContext)
        return DEMUX_RET::FILE_NOT_FOUND;

    while (true)
    {
        int ret = av_read_frame(formatContext, packet.get());

        if (ret < 0)
        {
            if (ret == AVERROR_EOF)
                return DEMUX_RET::END_OF_FILE;
            return DEMUX_RET::OTHER_ERRORS;
        }

        if (packet->stream_index == videoStreamIdx)
        {   
            PacketPtr tmpPacket(av_packet_alloc());
            if (!tmpPacket)
                return DEMUX_RET::OTHER_ERRORS;
            av_packet_move_ref(tmpPacket.get(), packet.get());
            if (videoBuffer->tryWrite(std::move(tmpPacket)))
                return DEMUX_RET::SUCCESSFULLY;
            return DEMUX_RET::BUFFER_IS_FULL;
        }
        if (packet->stream_index == audioStreamIdx)
        {
            PacketPtr tmpPacket(av_packet_alloc());
            if (!tmpPacket)
                return DEMUX_RET::OTHER_ERRORS;
            av_packet_move_ref(tmpPacket.get(), packet.get());
            if (audioBuffer->tryWrite(std::move(tmpPacket)))
                return DEMUX_RET::SUCCESSFULLY;
            return DEMUX_RET::BUFFER_IS_FULL;
        }
        av_packet_unref(packet.get());
    }
}

void Demuxer::seekFile(int64_t targetTS)
{   
    int ret = avformat_seek_file(formatContext, -1, INT64_MIN, targetTS,
        targetTS, 0);
    if (ret < 0)
        return;
    if (hasVideo())
        videoBuffer->clear();
    if (hasAudio())
        audioBuffer->clear();
}

AVStream* Demuxer::getVideoStream() const
{
    if (!formatContext)
    {
        // TODO: Implement logging system
        return nullptr;
    }

    if (!hasVideo())
    {
        // TODO: Implement logging system
        return nullptr;
    }

    return formatContext->streams[videoStreamIdx];
}

AVStream* Demuxer::getAudioStream() const
{
    if (!formatContext)
    {
        // TODO: Implement logging system
        return nullptr;
    }

    if (!hasAudio())
    {
        // TODO: Implement logging system
        return nullptr;
    }

    return formatContext->streams[audioStreamIdx];
}

}