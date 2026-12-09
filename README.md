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

## Install

### 1. Dependencies

Install `yt-dlp`, `ffmpeg`, and a C++ compiler.

Debian/Ubuntu:
```
sudo apt install yt-dlp ffmpeg g++
```

Arch:
```
sudo pacman -S yt-dlp ffmpeg gcc
```

macOS (Homebrew):
```
brew install yt-dlp ffmpeg gcc
```

### 2. Get the source

```
git clone https://github.com/eon5942/ytdl.git
cd ytdl
```

### 3. Build

```
g++ -std=c++17 -O2 ytdl.cpp -o ytdl
```

### 4. Install to PATH (optional)

```
sudo install -m 755 ytdl /usr/local/bin/ytdl
```

Now run `ytdl <url>` from anywhere.
