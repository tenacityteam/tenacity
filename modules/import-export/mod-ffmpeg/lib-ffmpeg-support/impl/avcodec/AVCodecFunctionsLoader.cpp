/**********************************************************************

  Audacity: A Digital Audio Editor

  AVCodecFunctionsLoaders.cpp

  Dmitry Vedenko

**********************************************************************/

#include "AVCodecFunctionsLoader.h"

#include <wx/dynlib.h>

#include "AVCodecFunctions.h"
#include "impl/DynamicLibraryHelpers.h"


bool LoadAVCodecFunctions(
   const wxDynamicLibrary& lib, AVCodecFunctions& functions)
{
   RESOLVE(av_packet_ref);
   RESOLVE(av_packet_unref);
   RESOLVE(av_init_packet);
   RESOLVE(avcodec_find_encoder);
   RESOLVE(avcodec_find_encoder_by_name);
   RESOLVE(avcodec_find_decoder);
   RESOLVE(avcodec_get_name);
   RESOLVE(avcodec_open2);
   RESOLVE(avcodec_is_open);
   RESOLVE(avcodec_alloc_context3);
   RESOLVE(av_codec_is_encoder);
   RESOLVE(avcodec_fill_audio_frame);
   RESOLVE(av_packet_alloc);
   RESOLVE(av_packet_free);
   RESOLVE(avcodec_free_context);
   RESOLVE(avcodec_parameters_to_context);
   RESOLVE(avcodec_parameters_from_context);
   RESOLVE(avcodec_send_packet);
   RESOLVE(avcodec_receive_frame);
   RESOLVE(avcodec_send_frame);
   RESOLVE(avcodec_receive_packet);
   RESOLVE(av_codec_iterate);

   // Introduced in avcodec 62 (FFmpeg 8)
   GET_SYMBOL(avcodec_get_supported_config);

   return GetAVVersion(lib, "avcodec_version", functions.AVCodecVersion);
}
