#include "compressor.hpp"

#include <avcpp/codeccontext.h>
#include <avcpp/formatcontext.h>
#include <avcpp/videorescaler.h>

#include <filesystem>
#include <string_view>
#include <system_error>

#include "configurator.hpp"
namespace convert2pgn {

std::filesystem::path Compressor::compress(const ProgramArgs &args) {
  g_logger.trace("Entered convert2pgn::Compressor::compress");
  std::error_code error;

  av::FormatContext ictx;
  av::Dictionary iopt;

  std::filesystem::path compressed_filename =
      std::filesystem::temp_directory_path() /
      std::format(
          "convert2pgn-compressed-{}-{}.webm",
          std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count(),
          std::filesystem::path(args.input_file).filename().string());
  if (std::filesystem::exists(compressed_filename)) {
    for (int i = 1; true; ++i) {
      auto new_filename = compressed_filename.stem().concat(std::format("-{}.webm", i));
      if (!std::filesystem::exists(new_filename)) {
        compressed_filename = new_filename;
        break;
      }
    }
  }

  if (args.is_input_image_sequence) {
    ictx.setFormat(av::InputFormat("image2"));
    iopt.set("framerate", "30"); // arbitrary number
  }

  ictx.openInput(args.input_file, iopt, error);
  if (error) {
    g_logger.fatal("Error opening input file {}: {}", args.input_file, error.message());
    throw ProgramError("input_file_error");
  }

  if (args.input_file.ends_with(".webm") && std::string_view(ictx.inputFormat().name()).contains("webm")) {
    std::filesystem::copy_file(args.input_file, compressed_filename, std::filesystem::copy_options::overwrite_existing);
    return compressed_filename;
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
  octx.openOutput(compressed_filename.string(), error);

  if (error) {
    g_logger.error("Error creating and opening unified output {}: {}", compressed_filename.string(), error.message());
    return std::filesystem::path();
  }

  av::Codec encodec = av::findEncodingCodec("libvpx-vp9"); // HAHHAHAHAHAHAHHAHAHAHHAH ENCODE + CODEC = ENCODEC XD XD
                                                           // XD XD XD......... sorry
  if (!encodec.canEncode()) {
    g_logger.error("Error opening encoder: libvpx-vp9 codec not "
                   "available\nThis is a build problem, contact the developer "
                   "if you're seeing this error.\nYou can temporarily use an "
                   "older version of the application until it gets fixed.");
    return std::filesystem::path();
  }

  av::Stream ovstream = octx.addStream(error);
  if (error) {
    g_logger.error("Error adding output stream: {}", error.message());
    return std::filesystem::path();
  }
  av::VideoEncoderContext ectx(ovstream);

  ectx.setWidth(8);
  ectx.setHeight(8);
  ectx.setPixelFormat(AV_PIX_FMT_YUVA420P);
  ectx.setTimeBase(av::Rational(1, 30));
  ovstream.setTimeBase(av::Rational(1, 30));

  av::Dictionary eopt;
  eopt.set("lossless", "1");
  eopt.set("auto-alt-ref", "0");
  eopt.set("deadline", "good");
  eopt.set("cpu-used", 2);

  ectx.open(eopt, error);

  av::VideoRescaler rescaler(ectx.width(), ectx.height(), AV_PIX_FMT_YUVA420P, dctx.width(), dctx.height(),
                             dctx.pixelFormat(), SWS_POINT);

  octx.writeHeader(error);
  if (error) {
    g_logger.error("Error writing headers: {}", error.message());
    return std::filesystem::path();
  }

  int64_t frame_index = 0;
  auto write = [&](const av::VideoFrame &raw_frame) {
    av::VideoFrame frame(AV_PIX_FMT_YUVA420P, ectx.width(), ectx.height());
    if (raw_frame) {
      rescaler.rescale(frame, raw_frame, error);
      if (error) {
        g_logger.error("Error rescaling frame: {}", error.message());
        throw ProgramError("temp");
      }
      frame.setPts(av::Timestamp(frame_index++, av::Rational(1, 30)));
    }

    av::Packet opkt = ectx.encode(raw_frame ? frame : av::VideoFrame(), error);
    if (error) {
      g_logger.error("Error forming output packet: {}", error.message());
      throw ProgramError("temp");
    }
    while (opkt) {
      opkt.setStreamIndex(ovstream.index());
      opkt.setTimeBase(ovstream.timeBase());
      octx.writePacket(opkt, error);
      if (error) {
        g_logger.error("Error writing output packet: {}", error.message());
        throw ProgramError("temp");
      }
      opkt = ectx.encode(av::VideoFrame(), error);
      if (error) {
        g_logger.error("Error flushing buffer in output packet: {}", error.message());
        throw ProgramError("temp");
      }
    }
  };

  try {
    while (true) {
      av::Packet ipkt = ictx.readPacket(error);
      if (error) {
        g_logger.fatal("Error reading input packet: {}", error.message());
        throw ProgramError("input_file_error");
      }
      if (!ipkt)
        break;

      if (ipkt.streamIndex() != ivstream_index) {
        continue;
      }

      av::VideoFrame frame = dctx.decode(ipkt, error);
      if (error) {
        g_logger.fatal("Error decoding frame: {}", error.message());
        throw ProgramError("input_file_error");
      }

      if (frame) {
        write(frame);
      }
    }

    while (true) {
      av::VideoFrame frame = dctx.decode(av::Packet(), error);
      if (error) {
        g_logger.fatal("Error flushing decoder: {}", error.message());
        throw ProgramError("input_file_error");
      }
      if (!frame)
        break;
      write(frame);
    }

    write(av::VideoFrame());
  } catch (const ProgramError &e) {
    if (std::string_view(e.what()) == "temp") {
      return std::filesystem::path();
    } else {
      throw;
    }
  }

  octx.writeTrailer(error);
  if (error) {
    g_logger.error("Error writing trailer: {}", error.message());
    return std::filesystem::path();
  }

  return compressed_filename;
}

} // namespace convert2pgn