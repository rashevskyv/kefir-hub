#include "video_subs.hpp"

#include <algorithm>
#include <cstdio>

namespace sphaira::video {
namespace {

auto ParseStamp(const std::string& s, size_t from) -> double {
    int h{}, m{}, sec{}, ms{};
    if (std::sscanf(s.c_str() + from, " %d:%d:%d%*c%d", &h, &m, &sec, &ms) < 3) {
        return -1.0;
    }
    return h * 3600.0 + m * 60.0 + sec + ms / 1000.0;
}

} // namespace

auto StripMarkup(std::string_view text) -> std::string {
    std::string out;
    out.reserve(text.size());
    char close{};
    for (size_t i = 0; i < text.size(); i++) {
        const char c = text[i];
        if (close) {
            close = c == close ? 0 : close;
        } else if (c == '<') {
            close = '>';
        } else if (c == '{') {
            close = '}';
        } else if (c == '\\' && i + 1 < text.size() && (text[i + 1] == 'N' || text[i + 1] == 'n')) {
            out += '\n';
            i++;
        } else if (c == '\\' && i + 1 < text.size() && text[i + 1] == 'h') {
            out += ' ';
            i++;
        } else if (c != '\r') {
            out += c;
        }
    }
    return out;
}

auto AssEventText(std::string_view event) -> std::string {
    size_t pos = 0;
    for (int i = 0; i < 8; i++) {
        pos = event.find(',', pos);
        if (pos == std::string_view::npos) {
            return StripMarkup(event); // not an event line: show what there is
        }
        pos++;
    }
    return StripMarkup(event.substr(pos));
}

auto ParseSrt(std::string_view data) -> std::vector<Cue> {
    std::vector<Cue> cues;
    if (data.substr(0, 3) == "\xEF\xBB\xBF") {
        data.remove_prefix(3);
    }

    Cue cue;
    bool in_cue = false;
    const auto flush = [&]{
        if (in_cue && !cue.text.empty()) {
            if (cue.text.back() == '\n') {
                cue.text.pop_back();
            }
            cues.push_back(std::move(cue));
        }
        cue = {};
        in_cue = false;
    };

    size_t pos = 0;
    while (pos <= data.size()) {
        auto end = data.find('\n', pos);
        if (end == std::string_view::npos) {
            end = data.size();
        }
        std::string line{data.substr(pos, end - pos)};
        pos = end + 1;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        const auto arrow = line.find("-->");
        if (arrow != std::string::npos) {
            flush();
            const auto start = ParseStamp(line, 0);
            const auto stop = ParseStamp(line, arrow + 3);
            if (start >= 0 && stop >= start) {
                cue.start = start;
                cue.end = stop;
                in_cue = true;
            }
        } else if (in_cue) {
            if (line.empty()) {
                flush();
            } else {
                cue.text += StripMarkup(line);
                cue.text += '\n';
            }
        }
    }
    flush();
    return cues;
}

void InsertCue(std::vector<Cue>& cues, Cue cue) {
    const auto it = std::upper_bound(cues.begin(), cues.end(), cue.start, [](double t, const Cue& c){ return t < c.start; });
    // the same cue read twice (after a seek) has the same start and text.
    for (auto back = it; back != cues.begin();) {
        --back;
        if (back->start < cue.start - 0.001) {
            break;
        }
        if (back->text == cue.text) {
            return;
        }
    }
    cues.insert(it, std::move(cue));
}

auto ActiveText(const std::vector<Cue>& cues, double time) -> std::string {
    std::string out;
    auto it = std::upper_bound(cues.begin(), cues.end(), time, [](double t, const Cue& c){ return t < c.start; });
    // a long cue may sit before some short ones: look back a few entries.
    int looked = 0;
    while (it != cues.begin() && looked++ < 6) {
        --it;
        if (time < it->end) {
            out = out.empty() ? it->text : it->text + '\n' + out;
        }
    }
    return out;
}

} // namespace sphaira::video
