#include "unifier.hpp"

#include <avcpp/formatcontext.h>
#include <avcpp/codeccontext.h>

#include <filesystem>
#include <system_error>

#include "configurator.hpp"
namespace convert2pgn::Unifier {

std::filesystem::path unify(const ProgramArgs& args) {
  g_logger.trace("Entered convert2pgn::Compressor::compress");
  std::error_code error;

  av::FormatContext ictx;
  av::Dictionary iopt;

  std::filesystem::path unified_filename = std::filesystem::temp_directory_path() / std::format("convert2pgn-unified-{}-{}", std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(), args.input_file);

  if (args.is_input_image_sequence) {
    ictx.setFormat(av::InputFormat("image2"));
    iopt.set("framerate", "30");  // arbitrary number
  }

  ictx.openInput(args.input_file, iopt, error);
  if (error) {
    g_logger.fatal("Error opening input file {}: {}", args.input_file, error.message());
    throw ProgramError("input_file_error");
  }

  if (args.input_file.ends_with(".webm") || std::string_view(ictx.inputFormat().name()).contains("webm")) {
    std::filesystem::copy_file(args.input_file, unified_filename);
    return unified_filename;
  }

  ictx.findStreamInfo(error);
  if (error) {
    g_logger.fatal("Error finding stream info in input file {}: {}", args.input_file, error.message());
    throw ProgramError("input_file_error");
  }
  
  int ivstream_index = -1;
  av::Stream ivstream;
  for (int i = 0; i < ictx.streamsCount(); ++i) {
    auto stream = ictx.stream(i);
    if (stream.isVideo()) {
      ivstream_index = i;
      ivstream = stream;
      break;
    }
  }
  if (ivstream_index == -1) {
    g_logger.fatal("Error getting video steam in input file {}: Video stream not found", args.input_file);
    throw ProgramError("input_file_error");
  }

  av::VideoDecoderContext dctx(ivstream);
  dctx.open(error);
  if (error) {
    g_logger.fatal("Error opening decoder: {}", error.message());
    throw ProgramError("decoder_error");
  }

  av::FormatContext octx;
  octx.setFormat(av::OutputFormat("webm"));
  octx.openOutput(unified_filename.string(), error);

  if (error) {
    g_logger.error("Error creating and opening unified output {}, trying to use file(s) directly: {}", unified_filename.string(), error.message());
    return std::filesystem::path();
  }

  av::Codec encodec = av::findEncodingCodec("libvpx-vp9"); // HAHHAHAHAHAHAHHAHAHAHHAH ENCODE + CODEC = ENCODEC XD XD XD XD XD......... sorry
  if (!encodec.canEncode()) {
    g_logger.error("Error opening encoder: libvpx-vp9 codec not available\nThis is a build problem, contact the developer if you're seeing this error.\nYou can temporarily use an older version of the application until it gets fixed.");
    return std::filesystem::path();
  }
   av::Stream ovstream = octx.addStream(encodec, error);
   


}

}  // namespace Compressor