# Golden movies

## Clean-room format and licence record

Inputs: public format facts from [MultimediaWiki USM](https://wiki.multimedia.cx/index.php/USM), [donmai's chunk description](https://listed.to/@donmai/24921/criware-s-usm-format-part-1), [IVF framing](https://wiki.multimedia.cx/index.php/IVF), and measurements of the owner's Steam build 10836033. No executable, disassembly or GoldenRE notes are inputs. Descriptions are not copied implementation code.

USM chunks have a four-byte identifier and big-endian u32 length excluding those eight bytes. The following 24-byte payload header has its payload offset at byte 1, big-endian padding length at bytes 2..3, channel at byte 4, type at byte 7, timestamp at bytes 8..11 and timebase at bytes 12..15. All extents must fit before subtraction. Types are data=0, header=1, section-end=2 and seek=3. CRID is the directory, @SFV video, @SFA audio. Header payloads are ordinary @UTF tables. The channel namespaces of video and audio are independent.

Measured: 38 objects, 1,326,857,216 bytes, no trailing bytes; 116,536 video data chunks, 182,466 channel-0 audio chunks, 182,280 channel-1 audio chunks. Every movie has one video header and two audio headers. All video headers have mpeg_codec=9; elementary data begins with a 32-byte DKIF/VP90 IVF header. Each video chunk contains exactly one little-endian IVF frame record (u32 length, u64 timestamp, encoded frame), with the IVF header additionally present on the first chunk. Every audio header has audio_codec=4, 48 kHz stereo HCA. There are no subtitle chunks in the measured corpus. Audio tracks remain distinct; they must not be mixed together. No claim about unseen subtitle or encryption formats is made.

Native qualification additionally validates all 76 reassembled movie HCA streams, including header CRC/framing: every cipher type is zero. P4CT001 decodes all 1,614 video frames and 2,584,889 audio sample frames (53.851854167 s, signed-16 RMS 3243.727492632). Its decoder reports colour matrix 6 (SMPTE170M/BT.601) and limited range, despite its HD dimensions. Explicit stream metadata wins; the owner-approved BT.709 default applies only to unspecified HD colour metadata. No encrypted-real-movie decode or listening audition is claimed.

Video uses FFmpeg 7.1.1's native `vp9` decoder, LGPL-2.1-or-later. This is the only new enabled codec; `mpeg2video`, `adpcm_adx` and M8d's `hca` stay enabled. No external codec library, avformat, demuxer, GPL, nonfree or version3 option is enabled. FFmpeg's internal VP9 dependencies are selected by configure, not another third-party library. The existing dynamically linked avcodec/avutil/swscale licence notices, shared-library replacement and corresponding-source packaging obligations apply. Audio uses M8d's HCA/ADX decoders; keys may only come from private `golden.hca_key`, never executable-derived constants.

The inherited M8d LGPL patch `ci/ffmpeg-7.1.1-hca-window-alignment.patch` gives the HCA window 32-byte alignment for SIMD without changing coefficients or arithmetic. Recipes compare a byte-exact installed patch sentinel, so existing caches rebuild after the patch changes. Shipping source bundles retain the `ci/<platform>/build_deps.sh` plus sibling `ci/patch` hierarchy. The USM derivative copies both inputs from its committed recipe; no SIMD disable is used.

Synthetic framing vectors must precede the native demuxer: truncated headers, length beyond input, offset before the payload header, padding exceeding length, absent/duplicate headers, wrong stream channel, and an IVF length inconsistent with its chunk are errors. A complete valid sequence consists of CRID header, video/audio headers, optional seek/end sections, and interleaved stream chunks. EOF is distinct from corruption. Unknown chunks cannot silently become successful playback.

The initial scan reads chunk headers, UTF metadata and IVF framing prefixes, not complete encoded stream bodies. Audio extraction reads only the selected channel directly into its one required contiguous compressed buffer. Video iteration reads only video bodies into a geometrically grown padded packet buffer; unrelated channels and metadata are skipped. This avoids loading/copying all video data again during census setup and audio reassembly.

## Player seam

Only Golden mode opens USM. The existing MWPLY handle, startup phase, frame numbering, loop release and task skip/destroy calls are retained; the PS2 SFD/MPEG-2/ADX route is separate. The VFS movie basename resolves under `data/movie/`, preferring an existing English `_E.usm` variant. `[golden] movie_audio_track=0` selects an embedded audio channel; other measured channels can be selected explicitly. Channel numbers are not claimed to identify a language without a separate language measurement.

Audio uses M8d's decoders, with the USM stream's sample count authoritative (codec guard samples are cropped). Playback waits for the first video picture before publishing an audio stream. Movie restart gets a fresh audio identity; skip/destroy releases its decoder and cuts the old mixer ring rather than draining it over the next scene.

Golden audio uses a per-instance opaque token, not the reusable guest player address. Every format/pull/progress callback validates that token under the audio lock. A callback already in flight when skip/restart replaces the player cannot decode or advance the replacement's clock.

Decoder construction and its filesystem reads happen before publication and outside the audio lock, so loading a movie cannot hold up unrelated mixer work.

The guest movie task has a fixed `0x118000`-byte image allocation and creates 640×448 or 640×368 rasters with PS2 power-of-two UVs. Sending native HD dimensions would overflow that allocation. The seam retains native decoded planes behind the existing guest stamp but reports only the caller's PS2-sized copy extent. The approved upload seam crops coded 1088 lines to the 1080-line display and uses cached libswscale with the source matrix/range, scaling into that raster. Native-size textures would require renderer/UV changes outside this seam; they are not silently claimed here. PNG qualification dumps retain native display resolution. Golden always uses the stamp; the PS2-only `P4PC_MOVIE_TILED` diagnostic is not used for VP9.

All 38 measured files have no subtitle stream; unknown chunk identifiers (including unseen subtitle formats) are explicit errors, not discarded subtitles. `_E` movie variants are selected as video assets, not synthesized text overlays. The census must be repeated before admitting a different build with subtitle chunks or encrypted VP9.

## Hardware decode (Android)

On Android the VP9 pictures come from the phone's hardware decoder when it has one, through the NDK's `AMediaCodec` (`src/platform/golden/golden_hwvideo.c`;
libmediandk is loaded with `dlopen`, so nothing new is linked and a device without it just has no decoder). libavcodec stays: it is the fallback, the oracle
and the decoder everywhere else. `movie.hwdecode` (`P4PC_MOVIE_HWDECODE`) is `auto` (default) or `off`.

- **Same player, same pictures.** The decoder is fed the packets the player's USM reader already produces and returns I420 planes in the same refcounted
  `AVFrame` as libavcodec's, so frame numbers, the display crop, the pace, the audio clock and the held-picture mechanism (`p4mpeg2_frame_hold`) are untouched.
  Packets are kept ahead of the player (six, growing when a decoder holds more) so the hardware works while the game does. Output layouts handled: NV12
  (`COLOR_FormatYUV420SemiPlanar`, with the format's stride, slice height and crop rectangle), planar I420, and Qualcomm's Venus NV12 when the format
  gives its stride; any other layout is a refusal.
- **Colour comes from the bitstream.** The matrix and range of each picture are read from the VP9 uncompressed header (`p4_vp9_frame_colour`: key frames and
  profile-0 intra-only frames, libavcodec's own mapping and defaults), never from the codec's colour aspects, which vendors fill in differently (the S20+'s
  Qualcomm decoder reports range 0 for a full-range stream). The BT.709 default for unspecified HD metadata is unchanged. Only the first frame of a
  superframe is parsed; the first-picture check below compares colour with libavcodec's too.
- **It is checked, then trusted.** The first `movie.hwverify` pictures (`P4PC_MOVIE_HWVERIFY`, default 1, `-1` all, `0` none) are decoded by libavcodec as well and
  compared byte for byte (VP9 decoding is exact by specification), so a wrong layout, crop, stride or colour on a phone nobody tried is caught before a frame is shown.
  The cost is one software decode of the first key frame, about 100-200 ms once on a little core, at the start of the movie, before the movie clock starts.
- **It cannot take the movie down.** A configuration refusal, no decoder, only Android's own software decoder (`c2.android.*`, `OMX.google.*`: no gain), an error,
  a picture that does not arrive (about 2-4 s), a wrong index, size or layout, an early end of stream, or a picture that differs from libavcodec's ends hardware
  decoding at that picture. The compressed packets since the last key frame the player still needs are kept (at most 96 MiB), libavcodec replays them from
  that key frame, drops the pictures already shown, and carries on: no picture repeated or skipped, the frame numbers the staff roll tests for equality intact. The
  cost of a failure is the decode of at most one key-frame interval at once. `golden_hwvideo_player` drives the player through a decoder that fails in each of these ways.
- MPEG-1/2 PS2 movies stay on libavcodec: they are cheap (2.6-3.7 ms a picture on a little core) and many phones have no hardware MPEG-2 decoder.
- `P4PC_MOVIE_HWTRACE=1` logs every MediaCodec call; the decoder, why there is none or why it failed, and the first-picture check are printed to stderr (logcat).

### GPU scaling (Android)

The upload used to scale the display crop to the 640x448 raster with libswscale on the CPU (`p4_golden_movie_rgba`): 17-25 ms a picture on a Cortex-A55, more than the
hardware decode leaves for the CPU to do. On Android (`movie.gpuscale`, `P4PC_MOVIE_GPUSCALE`: `auto` is on for Android and off elsewhere, `on`, `off`; `movie.gpu` /
`P4PC_MOVIE_GPU=0` switches every GPU movie path off) `p4gl_raster_set_yuv420_scaled` does it on the GPU from the same planes: the held picture's planes are uploaded
as R8 textures and one pass writes the raster, in the stream's matrix (BT.601, BT.709, BT.2020 non-constant) and range, full-range RGB, alpha 255. The scaler copies
libswscale's `SWS_BILINEAR` kernels, which were measured from libswscale 7.1.1 by impulse responses: luma and the vertical chroma are triangles of radius
`max(source/output, 1)` samples; horizontal chroma is scaled to *half the output width* and each sample is used for two output pixels (libswscale's default for RGB
output without `SWS_FULL_CHR_H_INT`); edges repeat; the weights are normalised. It is **not bit-exact** (libswscale works in 14/12-bit fixed point): `movie_scale_gles` /
`movie_scale_gl` bound it against the unchanged shipped libswscale (largest channel difference 6, mean 2.0), and on the S20+ (Adreno 650, GLES 3.2) the measured worst
case over ramps, hard edges and noise in every matrix and both ranges at 1920x1080, 1920x1088, 1280x720, 960x540 and 640x448 was 5 levels, mean 1.54 limited range
and 0.48 full range (the noise is the worst case: on a test-card frame the difference was at most 3-4 levels, mean 0.6, the rest being libswscale's own rounding). Desktop builds of the oracle (Windows x64 libswscale, with its x86 assembly) check the three movie sizes only: at 960x540 and at 640x448
(the output size, which libswscale converts without scaling) that libswscale differs from the shader by up to 12 and 120 levels, and the desktop never runs the GPU scaler.
Desktop pictures are unchanged: they stay byte for byte what libswscale makes.

## Reviewed adapter CRT pairs

These are exact `src/movie/mwply.c` caller/symbol grants, not file-wide or symbol-wide permissions. Compiler inlining places Golden construction inside `ply_open_stream`. The existing PS2 implementation and CRT guard logic remain unchanged.

| Caller | CRT symbol | Reason |
|---|---|---|
| `movie_time` | `pthread_mutex_lock` | Snapshot Golden played-sample clock state. |
| `movie_time` | `pthread_mutex_unlock` | Release that native clock snapshot. |
| `p4pc_movie_audio_current` | `pthread_mutex_lock` | Read the published Golden instance identity. |
| `p4pc_movie_audio_current` | `pthread_mutex_unlock` | Finish the identity snapshot before mixer work. |
| `p4pc_movie_audio_format` | `pthread_mutex_lock` | Validate the token and read its live decoder format. |
| `p4pc_movie_audio_format` | `pthread_mutex_unlock` | Release the protected format snapshot. |
| `p4pc_movie_audio_played` | `pthread_mutex_lock` | Validate the token before updating its played counter. |
| `p4pc_movie_audio_played` | `pthread_mutex_unlock` | Publish only that instance's clock progress. |
| `p4pc_movie_audio_pull` | `pthread_mutex_lock` | Keep the validated Golden decoder alive during PCM pull. |
| `p4pc_movie_audio_pull` | `pthread_mutex_unlock` | Release decoder ownership after the pull. |
| `p4pc_mwply_get_cur_frm` | `pthread_mutex_lock` | Synchronize Golden frame/clock and publication state. |
| `p4pc_mwply_get_cur_frm` | `pthread_mutex_unlock` | Publish the completed Golden frame/state update. |
| `ply_close_stream` | `pthread_mutex_lock` | Revoke the audio identity before freeing its decoder. |
| `ply_close_stream` | `pthread_mutex_unlock` | Finish teardown before another callback can inspect state. |
| `ply_open_stream` | `pthread_mutex_lock` | Reserve/publish a new native decoder identity. |
| `ply_open_stream` | `pthread_mutex_unlock` | Permit mixer work during unpublished construction and after publication. |
| `ply_open_stream` | `memcpy` | Copy the length-checked basename into the native stem buffer. |
| `ply_open_stream` | `strcspn` | Find the extension boundary in the terminated native movie path. |
