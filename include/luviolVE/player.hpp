#pragma once

#include <luviolVE/demuxer.hpp>
#include <luviolVE/videoDecoder.hpp>
#include <luviolVE/videoRenderer.hpp>
#include <luviolVE/audioDecoder.hpp>
#include <luviolVE/playbackClock.hpp>

namespace lvlve
{

struct PlayerState
{   
    double curTime = 0;
    double duration = 0;
    GLuint texture = 0;
    int    videoW = 0;
    int    videoH = 0;
    bool   playing = false;
};

class Player
{
public:
    Player();

    void open(const std::string& path);
    void update();
    void togglePlay();
    void seek(double t);

    PlayerState getState() const 
    {   
        if (!vDecoder || !vRenderer)
            return {};

        return
        {
            clock.time(),
            static_cast<double>(demuxer->getDurationMedia() / AV_TIME_BASE),
            vRenderer->getOutputTexture(),
            vDecoder->getVideoWidth(),
            vDecoder->getVideoHeight(),
            clock.isPlaying()
        };
    }
private:
    void restore();
    void previewFrame();
    void packetReceipt();
    void vFrameReceipt();
    void play();
    void pause();

    PlaybackClock clock;
    std::unique_ptr<PacketRingBuffer> videoBuffer;
    std::unique_ptr<PacketRingBuffer> audioBuffer;
    std::unique_ptr<Demuxer> demuxer;
    std::unique_ptr<VideoDecoder> vDecoder;
    std::unique_ptr<VideoRenderer> vRenderer;
    std::unique_ptr<AudioDecoder> aDecoder;

    AVFrame* currentFrame = nullptr;

    bool inputEnded = false;
    bool playbackEnded = false;
};

}
