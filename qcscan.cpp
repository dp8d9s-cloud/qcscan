// Defaults on a 0-255 RGB scale: duplicate MAD <= 0.5, mean BT.601 luma <= 10.
// Frame indices are zero-based. Both endpoints are inclusive.
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace std;

string quote(const string& path) {
    string result = "'";
    for (char c : path) result += c == '\'' ? "'\\''" : string(1,c);
    return result + "'";
}

struct Pipe {
    FILE* file;
    explicit Pipe(const string& command) : file(popen(command.c_str(), "r")) {
        if (!file) throw runtime_error("Cannot open pipe");
    }
    Pipe(const Pipe&) = delete;
    Pipe& operator=(const Pipe&) = delete;
    ~Pipe() { if (file) pclose(file); }
    void finish(const string& name) {
        bool failed = ferror(file);
        int status = pclose(file);
        file = nullptr;
        if (failed || status != 0) throw runtime_error(name + " failed");
    }
};

double number(const string& s) {
    size_t used;
    double x = stod(s, &used);
    if (used != s.size() || !isfinite(x)) throw runtime_error("Invalid number " + s);
    return x;
}

double rate(const string& s) {
    auto slash = s.find('/');
    if (slash == string::npos) return 0;
    double denominator = number(s.substr(slash+1));
    return denominator > 0 ? number(s.substr(0,slash))/denominator : 0;
}

struct Runs {
    struct Range { size_t first, last; };
    vector<Range> ranges;
    size_t total = 0;
    void add(size_t first, size_t last) {
        // Consecutive duplicate transitions overlap by one frame.
        if (!ranges.empty() && ranges.back().last + 1 == last) {
            ranges.back().last = last;
            ++total;
        } else {
            ranges.push_back({first,last});
            total += last-first+1;
        }
    }
    void print(ostream& out, double fps) const {
        if (ranges.empty()) { out << "None.\n\n"; return; }
        out << "| Start frame | End frame | Length (frames) | Start (s) | End (s) |\n"
               "|---:|---:|---:|---:|---:|\n";
        for (auto r : ranges)
            out << "| " << r.first << " | " << r.last << " | " << r.last-r.first+1
                << " | " << r.first/fps << " | " << r.last/fps << " |\n";
        out << '\n';
    }
};

int main(int argc, char** argv) try {
    const string usage = "Usage: qcscan <video.mp4> [--dup-threshold X] [--black-threshold Y] [--out PATH]";
    if (argc < 2 || argc%2) throw runtime_error(usage);
    fs::path input(argv[1]), output = input.parent_path()/"report.md";
    double dup = 0.5, black = 10;
    for (int i=2; i<argc; i+=2) {
        string key = argv[i];
        if (key == "--out") output = argv[i+1];
        else if (key == "--dup-threshold") dup = number(argv[i+1]);
        else if (key == "--black-threshold") black = number(argv[i+1]);
        else throw runtime_error(usage);
    }
    if (dup<0 || dup>255 || black<0 || black>255)
        throw runtime_error("Thresholds must be in [0,255]");
    if (fs::exists(output) && fs::equivalent(input,output))
        throw runtime_error("Output would overwrite input");

    string path = quote(fs::absolute(input).string());
    Pipe probe("ffprobe -v error -select_streams v:0 -show_entries "
               "stream=width,height,avg_frame_rate,r_frame_rate,duration -of default=nw=1 " + path);
    map<string,string> meta;
    char line[512];
    while (fgets(line,sizeof line,probe.file)) {
        string s(line);
        auto sep = s.find('=');
        if (sep != string::npos) meta[s.substr(0,sep)] = s.substr(sep+1,s.find_first_of("\r\n")-sep-1);
    }
    probe.finish("ffprobe");
    if (!meta.count("width")) throw runtime_error("No video stream");
    int w = stoi(meta.at("width")), h = stoi(meta.at("height"));
    double fps = rate(meta["avg_frame_rate"]);
    if (fps <= 0) fps = rate(meta["r_frame_rate"]);
    if (w<=0 || h<=0 || fps<=0 || size_t(w)>numeric_limits<size_t>::max()/3/h)
        throw runtime_error("Invalid video dimensions or frame rate");
    size_t pixels = size_t(w)*h;
    vector<unsigned char> current(pixels*3), previous(current.size());
    Pipe decoder("ffmpeg -nostdin -v error -xerror -i " + path +
                 " -map 0:v:0 -vsync 0 -pix_fmt rgb24 -f rawvideo pipe:1");
    Runs duplicates, blacks;
    size_t count = 0;
    while (size_t bytes = fread(current.data(),1,current.size(),decoder.file)) {
        if (bytes != current.size()) throw runtime_error("Incomplete raw frame");
        uint64_t luma = 0, difference = 0;
        for (size_t i=0; i<bytes; i+=3)
            luma += 299*current[i] + 587*current[i+1] + 114*current[i+2];
        if (luma/(1000.0*pixels) <= black) blacks.add(count,count);
        if (count) {
            for (size_t i=0; i<bytes; ++i)
                difference += abs(int(current[i])-int(previous[i]));
            if (double(difference)/bytes <= dup) duplicates.add(count-1,count);
        }
        current.swap(previous);
        ++count;
    }
    decoder.finish("ffmpeg");
    if (!count) throw runtime_error("No decoded frames");
    string duration = meta["duration"];
    double seconds = duration.empty() || duration=="N/A" ? count/fps : number(duration);
    ostringstream out;
    out << "# Video QC — " << input.filename().string() << "\n\n"
        << "- Resolution: " << w << " x " << h << "\n"
        << "- FPS: " << setprecision(12) << fps << "\n"
        << "- Total frames: " << count << "\n"
        << "- Duration: " << fixed << setprecision(6) << seconds << " s\n\n"
        << defaultfloat << setprecision(15)
        << "Thresholds (0–255, inclusive): RGB mean absolute difference <= " << dup
        << " (default 0.5), mean BT.601 luma <= " << black << " (default 10).\n\n"
        << "Frames are zero-based and inclusive. Times are frame onset times (index / FPS).\n\n"
        << fixed << setprecision(6) << "## Duplicate/frozen runs\n\n";
    duplicates.print(out,fps);
    out << "## Black runs\n\n";
    blacks.print(out,fps);
    out << "## Summary\n\n- Duplicate runs: " << duplicates.ranges.size()
        << "\n- Total frames in duplicate runs: " << duplicates.total
        << "\n- Black runs: " << blacks.ranges.size()
        << "\n- Total black frames: " << blacks.total << "\n";
    ofstream report(output);
    report << out.str();
    report.close();
    if (!report) throw runtime_error("Cannot write " + output.string());
    cout << out.str();
    return 0;
} catch (const exception& e) {
    cerr << "qcscan: " << e.what() << '\n';
    return 1;
}
