# ytdl

Thin C++ wrapper around `yt-dlp` + `ffmpeg` that downloads a video and re-encodes it to a chosen container/format.

## Usage

```
ytdl <url> [-v|--video-only] [-a|--audio-only] [-f|--format <ext>]
```

- default: full video+audio to `mp4`
- audio-only defaults to `mp3`

Video formats: `mp4 mkv webm avi mov m4v gif mpg ts flv 3gp ogv wmv`
Audio formats: `mp3 m4a aac flac wav ogg opus wma m4b aiff`

## Build

```
g++ -std=c++17 -O2 ytdl.cpp -o ytdl
```

## Dependencies

- `yt-dlp`
- `ffmpeg`
