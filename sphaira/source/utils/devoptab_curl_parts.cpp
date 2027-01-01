#include "utils/devoptab_curl_device.hpp"
#include "app.hpp"
#include "direct_link.hpp"
#include "log.hpp"

#include <algorithm>
#include <cstdio>
#include <deque>

// A big file from the local network comes over several connections at once: each one asks for its own part of the
// file, and the reader gets the parts in order. One connection loses speed with each lost Wi-Fi packet.
namespace sphaira::devoptab::common {
namespace {

// a part fits in the buffer of its connection, so a connection never waits for the reader.
constexpr size_t PART_SIZE = PushPullThreadData::MAX_BUFFER_SIZE;
constexpr size_t MIN_STREAK = 1024 * 512;      // asked for in order since the last seek: headers stay on one connection
constexpr size_t MIN_LEFT = 1024 * 1024 * 32;  // less than this is not worth the extra connections
constexpr size_t PULL_SIZE = 1024 * 256;       // how long the reader waits on one part before it looks at the others

constexpr size_t MAX_CONNECTIONS = 4;
constexpr size_t MAX_PARTS = 8;                // with the parts that are received and not read yet

} // namespace

struct CurlParts {
    struct Part {
        PushThreadData* data{};
        CURL* curl{};
        size_t left{}; // bytes that the reader has not taken yet
    };

    std::deque<Part> parts{};
    size_t next{}; // where the next part starts
    u64 generation{GetCurlCancelGeneration()};
};

namespace {

void DestroyPart(CurlParts::Part& part) {
    // a stuck thread still uses the handle: it must outlive us.
    if (DestroyTransfer(part.data)) {
        curl_easy_cleanup(part.curl);
    }
}

} // namespace

void MountCurlDevice::DropStream(CurlFileState* state) {
    if (!state->push_data) {
        return;
    }
    if (!DestroyTransfer(state->push_data)) {
        // the leaked zombie thread still owns the old curl handle: continue with a fresh one.
        state->curl = curl_easy_init();
    }
    state->push_data = nullptr;
}

void MountCurlDevice::DropParts(CurlFileState* state) {
    if (!state->parts) {
        return;
    }
    for (auto& part : state->parts->parts) {
        part.data->Cancel();
    }
    for (auto& part : state->parts->parts) {
        DestroyPart(part);
    }
    delete state->parts;
    state->parts = nullptr;
}

auto MountCurlDevice::GetText(const std::string& url) -> std::string {
    std::string out{};
    if (auto* handle = curl_easy_init()) {
        curl_set_common_options(handle, url);
        curl_easy_setopt(handle, CURLOPT_TIMEOUT, 25L); // the server starts its network before it answers: 3 s on a PC, 16 s on a USB adapter
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, &out);
        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, +[](const char* ptr, size_t size, size_t n, void* user) -> size_t {
            auto& s = *static_cast<std::string*>(user);
            return s.size() + size * n > 4096 ? 0 : (s.append(ptr, size * n), size * n);
        });
        if (curl_perform_cancellable(handle) != CURLE_OK) {
            out.clear();
        }
        curl_easy_cleanup(handle);
    }
    return out;
}

bool MountCurlDevice::CanReadParts(const CurlFileState* state, size_t len) const {
    return state->parts || (state->lan && !state->one_connection && App::IsApplication()
        && state->streak + len >= MIN_STREAK && state->offset < state->size && state->size - state->offset >= MIN_LEFT);
}

bool MountCurlDevice::AddPart(CurlFileState* state) {
    auto& p = *state->parts;
    CurlParts::Part part{};
    part.left = std::min(PART_SIZE, state->size - p.next);
    part.curl = curl_easy_init();
    if (!part.curl) {
        return false;
    }

    part.data = new PushThreadData{part.curl};
    part.data->ranged = true;
    curl_set_common_options(part.curl, state->url);
    // the share holds the open connections too, and those must not be shared by threads that run at once.
    curl_easy_setopt(part.curl, CURLOPT_SHARE, nullptr);
    // a server with one thread serves the next part only after this connection is closed.
    curl_easy_setopt(part.curl, CURLOPT_FORBID_REUSE, 1L);
    curl_easy_setopt(part.curl, CURLOPT_ACCEPT_ENCODING, nullptr);
    curl_easy_setopt(part.curl, CURLOPT_LOW_SPEED_TIME, 15L); // never paused by the reader: silence is a dead link
    curl_easy_setopt(part.curl, CURLOPT_WRITEFUNCTION, PushThreadData::push_thread_callback);
    curl_easy_setopt(part.curl, CURLOPT_WRITEDATA, part.data);
    char range[64];
    std::snprintf(range, sizeof(range), "%zu-%zu", p.next, p.next + part.left - 1);
    curl_easy_setopt(part.curl, CURLOPT_RANGE, range);

    if (R_FAILED(part.data->CreateAndStart())) {
        delete part.data;
        curl_easy_cleanup(part.curl);
        return false;
    }

    p.next += part.left;
    p.parts.push_back(part);
    return true;
}

ssize_t MountCurlDevice::ReadParts(CurlFileState* state, char* ptr, size_t len) {
    if (!state->parts) {
        log_write("[CURL] several connections from offset %zu\n", state->offset);
        DropStream(state);
        state->parts = new CurlParts{};
        state->parts->next = state->offset;
        if (!state->direct && state->size - state->offset >= direct_link::MIN_SIZE) {
            const auto generation = state->parts->generation;
            state->direct = direct_link::Enter(state->url, [this](auto& url) { return GetText(url); },
                [generation] { return generation != GetCurlCancelGeneration(); });
        }
    }

    auto& p = *state->parts;
    size_t done{};
    bool failed{};
    while (done < len && state->offset < state->size) {
        if (p.generation != GetCurlCancelGeneration()) {
            return -EIO;
        }

        size_t running = std::ranges::count_if(p.parts, [](auto& e) { return e.data->IsRunning(); });
        while (running < MAX_CONNECTIONS && p.parts.size() < MAX_PARTS && p.next < state->size && AddPart(state)) {
            running++;
        }

        // a short read: the caller goes on with one connection from the same offset.
        if (p.parts.empty()) {
            failed = true;
            break;
        }

        auto& part = p.parts.front();
        auto want = std::min(len - done, part.left);
        if (part.data->IsRunning()) {
            want = std::min(want, PULL_SIZE);
        }

        const auto got = part.data->PullData(ptr + done, want, false);
        done += got;
        part.left -= got;
        state->offset += got;
        if (got < want) {
            if (p.generation != GetCurlCancelGeneration()) {
                return -EIO;
            }
            log_write("[CURL] a part failed at %zu, code: %ld\n", state->offset, part.data->code);
            failed = true;
            break;
        }

        if (!part.left) {
            DestroyPart(part);
            p.parts.pop_front();
        }
    }

    if (failed) {
        DropParts(state);
        if (state->direct) { // the direct network is lost: the next read starts the parts again, over the router
            direct_link::GiveUp(state->url);
            direct_link::Leave();
            state->direct = false;
        } else {
            state->one_connection = true;
        }
    }
    return done;
}

} // namespace sphaira::devoptab::common
