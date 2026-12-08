#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;

enum Mode { FULL, VIDEO, AUDIO };

struct Fmt {
    const char* ext;
    const char* vcodec;
    const char* acodec;
    const char* extra;
};

static const std::pair<const char*, Fmt> kVideo[] = {
    {"mp4",  {"mp4",  "libx264",      "aac",         "-movflags +faststart"}},
    {"mkv",  {"mkv",  "libx264",      "aac",         nullptr}},
    {"webm", {"webm", "libvpx-vp9",   "libopus",     nullptr}},
    {"avi",  {"avi",  "mpeg4",        "libmp3lame",  nullptr}},
    {"mov",  {"mov",  "libx264",      "aac",         "-movflags +faststart"}},
    {"m4v",  {"m4v",  "libx264",      nullptr,       nullptr}},
    {"gif",  {"gif",  "gif",          nullptr,       "-loop 0"}},
    {"mpg",  {"mpg",  "mpeg2video",   "mp2",         nullptr}},
    {"mpeg", {"mpg",  "mpeg2video",   "mp2",         nullptr}},
    {"ts",   {"ts",   "libx264",      "aac",         nullptr}},
    {"flv",  {"flv",  "flv",          "libmp3lame",  nullptr}},
    {"3gp",  {"3gp",  "libx264",      "aac",         nullptr}},
    {"ogv",  {"ogv",  "libtheora",    "libvorbis",   nullptr}},
    {"wmv",  {"wmv",  "wmv2",         "wmav2",       nullptr}},
};

static const std::pair<const char*, Fmt> kAudio[] = {
    {"mp3",  {"mp3",  nullptr, "libmp3lame",         nullptr}},
    {"m4a",  {"m4a",  nullptr, "aac",                nullptr}},
    {"aac",  {"aac",  nullptr, "aac",                "-f adts"}},
    {"flac", {"flac", nullptr, "flac",               nullptr}},
    {"wav",  {"wav",  nullptr, "pcm_s16le",          nullptr}},
    {"ogg",  {"ogg",  nullptr, "libvorbis",          nullptr}},
    {"opus", {"opus", nullptr, "libopus",            nullptr}},
    {"wma",  {"wma",  nullptr, "wmav2",              nullptr}},
    {"m4b",  {"m4b",  nullptr, "aac",                nullptr}},
    {"aiff", {"aiff", nullptr, "pcm_s16be",          nullptr}},
};

static int run(const std::vector<std::string>& args) {
    std::vector<char*> argv;
    for (const auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    pid_t pid = fork();
    if (pid == 0) {
        execvp(argv[0], argv.data());
        perror("execvp");
        _exit(127);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
}

static std::string capture(const std::vector<std::string>& args) {
    std::string cmd;
    for (const auto& a : args) {
        if (!cmd.empty()) cmd += ' ';
        cmd += '\'';
        for (char c : a) { if (c == '\'') cmd += "'\\''"; else cmd += c; }
        cmd += '\'';
    }
    std::string out;
    FILE* p = popen(cmd.c_str(), "r");
    if (!p) return out;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, p)) > 0) out.append(buf, n);
    pclose(p);
    if (!out.empty() && out.back() == '\n') out.pop_back();
    return out;
}

static std::string safe(const std::string& s) {
    std::string r;
    for (char c : s)
        r += (c < 32 || std::string("/\\:*?\"<>|").find(c) != std::string::npos) ? '_' : c;
    if (r.empty()) r = "video";
    if (r.size() > 120) r.resize(120);
    return r;
}

static void split(const char* s, std::vector<std::string>& out) {
    if (!s) return;
    std::string cur;
    for (const char* p = s;; ++p) {
        if (*p == ' ' || *p == '\0') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
            if (*p == '\0') break;
        } else cur += *p;
    }
}

static bool find_fmt(const std::string& name, Mode m, Fmt& out) {
    if (m == AUDIO) {
        for (auto& e : kAudio) if (name == e.first) { out = e.second; return true; }
    } else {
        for (auto& e : kVideo) if (name == e.first) { out = e.second; return true; }
    }
    return false;
}

static void usage() {
    std::cerr <<
        "usage: ytdl <url> [-v|--video-only] [-a|--audio-only] [-f|--format <ext>]\n"
        "\n"
        "video formats:  mp4 mkv webm avi mov m4v gif mpg ts flv 3gp ogv wmv\n"
        "audio formats:  mp3 m4a aac flac wav ogg opus wma m4b aiff\n"
        "\n"
        "default: full video+audio to mp4  (audio-only defaults to mp3)\n";
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }

    std::string url, fmt;
    Mode mode = FULL;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-a" || a == "--audio-only") mode = AUDIO;
        else if (a == "-v" || a == "--video-only") mode = VIDEO;
        else if (a == "-f" || a == "--format") { if (i + 1 < argc) fmt = argv[++i]; }
        else if (a == "-h" || a == "--help") { usage(); return 0; }
        else url = a;
    }
    if (url.empty()) { usage(); return 1; }
    if (fmt.empty()) fmt = (mode == AUDIO) ? "mp3" : "mp4";

    Fmt f;
    if (!find_fmt(fmt, mode, f)) {
        std::cerr << "unknown format: " << fmt << "\n";
        usage();
        return 1;
    }

    std::vector<std::string> yt = {"yt-dlp", "--no-playlist", "-o", "ytdl_tmp.%(ext)s"};
    if (mode == AUDIO)      { yt.push_back("-f"); yt.push_back("bestaudio/best"); }
    else if (mode == VIDEO) { yt.push_back("-f"); yt.push_back("bestvideo/best"); }
    else                    { yt.push_back("-f"); yt.push_back("best"); }
    yt.push_back(url);

    std::cout << "downloading...\n";
    if (run(yt) != 0) { std::cerr << "download failed\n"; return 1; }

    std::string src;
    for (const auto& e : fs::directory_iterator(".")) {
        std::string n = e.path().filename().string();
        if (n.rfind("ytdl_tmp.", 0) == 0) { src = e.path().string(); break; }
    }
    if (src.empty()) { std::cerr << "no downloaded file found\n"; return 1; }

    std::string title = capture({"yt-dlp", "--get-title", url});
    std::string out = (title.empty() ? std::string("video") : safe(title)) + "." + f.ext;

    std::vector<std::string> ff = {"ffmpeg", "-y", "-i", src};
    if (mode == AUDIO) {
        ff.push_back("-vn");
        if (f.acodec) { ff.push_back("-c:a"); ff.push_back(f.acodec); }
    } else {
        if (f.vcodec) { ff.push_back("-c:v"); ff.push_back(f.vcodec); }
        if (mode == VIDEO) ff.push_back("-an");
        else if (f.acodec) { ff.push_back("-c:a"); ff.push_back(f.acodec); }
    }
    std::vector<std::string> extra;
    split(f.extra, extra);
    ff.insert(ff.end(), extra.begin(), extra.end());
    ff.push_back(out);

    std::cout << "encoding to " << out << "...\n";
    int rc = run(ff);
    fs::remove(src);
    if (rc != 0) { std::cerr << "encode failed\n"; return 1; }

    std::cout << "saved " << out << "\n";
    return 0;
}
