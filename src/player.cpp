#include <luviolVE/player.hpp>

namespace lvlve
{

Player::Player()
    : clock()
{}

void Player::open(const std::string& path)
{   
    auto newDemuxer = std::make_unique<Demuxer>(path, videoBuffer,
        audioBuffer);

    restore();

    if (newDemuxer->hasVideo())
    {   
        videoBuffer = std::make_unique<PacketRingBuffer>
            (kVideoPacketCapacity, kMaxVideoPacketBytes);
        auto newVDecoder = std::make_unique<VideoDecoder>
            (newDemuxer->getVideoStream(), videoBuffer);
        auto newVRenderer = std::make_unique<VideoRenderer>
            (newVDecoder->getVideoWidth(), newVDecoder->getVideoHeight());
        vDecoder = std::move(newVDecoder);
        vRenderer = std::move(newVRenderer);
    }

    if (newDemuxer->hasAudio())
    {
        audioBuffer = std::make_unique<PacketRingBuffer>
            (kAudioPacketCapacity, kMaxAudioPacketBytes);
    }

    demuxer = std::move(newDemuxer);
    
    currentFrame = nullptr;

    clock.pause();
    clock.timeRewind(0);
    inputEnded = false;
    playbackEnded = false;

    if (demuxer->hasVideo())
    {  
        previewFrame(); 
    }
        
}

void Player::restore()
{
    if (videoBuffer)
        videoBuffer->clear();
    else
        videoBuffer = nullptr;
    vDecoder = nullptr;
    vRenderer = nullptr;
    if (audioBuffer)
        audioBuffer->clear();
    else
        audioBuffer = nullptr;
}

void Player::previewFrame()
{
    DEMUX_RET demuxRet = DEMUX_RET::DEFAULT;
    VDECODER_RET vDecoderRet = VDECODER_RET::DEFAULT;

    if (!demuxer->hasVideo())
        return;

    while (vDecoderRet != VDECODER_RET::SUCCESSFULLY)
    {
        demuxRet = demuxer->readNextPacket();
        if (demuxRet != DEMUX_RET::SUCCESSFULLY)
            return;
        vDecoderRet = vDecoder->getNextFrame(inputEnded, currentFrame);
    }
    vRenderer->render(currentFrame); 
}

void Player::packetReceipt()
{
    DEMUX_RET demuxRet = DEMUX_RET::DEFAULT;

    do demuxRet = demuxer->readNextPacket();
    while (demuxRet == DEMUX_RET::DEFAULT);
    if (demuxRet == DEMUX_RET::END_OF_FILE) 
        inputEnded = true;
}

void Player::vFrameReceipt()
{
    VDECODER_RET vDecoderRet = VDECODER_RET::DEFAULT;
    if (!currentFrame)
        vDecoderRet = vDecoder->getNextFrame(inputEnded, currentFrame);
    if (vDecoderRet == VDECODER_RET::END_OF_FILE)
        playbackEnded = true;
}

void Player::update()
{
    if (!demuxer || !((vDecoder && vRenderer) || aDecoder))
        return;

    packetReceipt();
    vFrameReceipt();

    if (playbackEnded)
    {
        clock.pause();
        return;
    }

    if (currentFrame)
    {
        double ptsSeconds = currentFrame->best_effort_timestamp *
            av_q2d(demuxer->getVideoTimeBase());
        if (ptsSeconds <= clock.time())
        {
            vRenderer->render(currentFrame);
            currentFrame = nullptr;
        }
    }
}

void Player::play()
{
    if (!vDecoder)
        return;
    if (playbackEnded)
    {
        seek(0);
    }
    clock.play();
}

void Player::pause()
{
    clock.pause();
}

void Player::togglePlay()
{
    if (clock.isPlaying())
        pause();
    else
        play();
}

void Player::seek(double t)
{   
    if (!(vDecoder || aDecoder))
        return;

    int64_t targetTS = static_cast<int64_t>(t * AV_TIME_BASE);

    if (targetTS < 0 || targetTS > demuxer->getDurationMedia())
        return;
    
    clock.timeRewind(t);
    demuxer->seekFile(targetTS);
    inputEnded = false;
    playbackEnded = false;

    if (demuxer->hasVideo())
    {
        vDecoder->setTargetTS(targetTS);
        previewFrame();
    }
}

}
