/**********************************************************************

  Audacity: A Digital Audio Editor

  AVPacketWrapper.cpp

  Dmitry Vedenko

**********************************************************************/

#include "AVPacketWrapper.h"

#include "FFmpegFunctions.h"

AVPacketWrapper::AVPacketWrapper(const FFmpegFunctions& ffmpeg) noexcept
    : mFFmpeg(ffmpeg)
{
}

AVPacket* AVPacketWrapper::GetWrappedValue() noexcept
{
   return mAVPacket;
}

const AVPacket* AVPacketWrapper::GetWrappedValue() const noexcept
{
   return mAVPacket;
}

AVPacketWrapper::~AVPacketWrapper()
{
   if (mAVPacket != nullptr)
   {
      mFFmpeg.av_packet_free(&mAVPacket);
   }
}
