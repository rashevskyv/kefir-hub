// The order of the ns calls, the raw command 2010 layout and the hand-over between the two consoles
// follow ShareBridge (https://github.com/Cristonimus/ShareBridge, MIT, (c) 2026 Cristonimus).

#include "update_share_net.hpp"

#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "title_info.hpp"
#include "update_share_server.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace sphaira::update_share {
namespace {

static_assert(sizeof(MetaKey) == sizeof(NcmContentMetaKey));
static_assert(sizeof(Offer::records[0]) == sizeof(NsApplicationDeliveryInfo));

#ifdef __SWITCH2__
constexpr u8 PLATFORM = 2;
#else
constexpr u8 PLATFORM = 1;
#endif

constexpr u8 PROPER_PROGRAM_EXISTS = 0x08; // content meta attribute: a separate Switch 2 version

// ns gives out share records and takes share requests only while its background server is stopped.
struct RequestServerStopper {
    RequestServerStopper() {
        rc = nsGetRequestServerStopper(&stopper);
        if (R_FAILED(rc)) {
            log_write("[UPDATE] stopper: 0x%X\n", rc);
        }
    }
    ~RequestServerStopper() {
        if (R_SUCCEEDED(rc)) {
            nsRequestServerStopperClose(&stopper);
        }
    }
    NsRequestServerStopper stopper{};
    Result rc{};
};

// shows the progress and, in the log, the speed: the figure that decides whether installing here is usable.
struct Meter {
    explicit Meter(ui::InstallProgress* progress) : m_progress{progress} {}
    ~Meter() { Log(); }

    void Update(s64 done, s64 total) {
        m_done = done;
        m_progress->UpdateInstallTransfer(done, total);
        m_progress->UpdateInstallReadWrite(done, done);
        if (Now() - m_logged > 15 * SECOND) {
            Log();
        }
    }

private:
    void Log() {
        m_logged = Now();
        const auto ms = std::max<u64>(1, (m_logged - m_start) / 1'000'000);
        log_write("[UPDATE] %ld bytes in %lu ms, %lu KiB/s\n", m_done, ms, m_done * 1000 / 1024 / ms);
    }

    ui::InstallProgress* m_progress;
    const u64 m_start{Now()};
    u64 m_logged{m_start};
    s64 m_done{};
};

// waits for the system's transfer. `server`: this console serves the file itself.
Result WaitSystem(ui::InstallProgress* progress, AsyncResult* a, u64 app_id, bool sending, const FileServer* server = nullptr) {
    Meter meter{progress};
    while (true) {
        const auto wait_rc = asyncResultWait(a, 50'000'000);
        if (R_SUCCEEDED(wait_rc)) {
            const auto rc = asyncResultGet(a);
            log_write("[UPDATE] the system finished: 0x%X\n", rc);
            // a file that could not be read is the reason, not what the system made of it
            const auto failure = R_FAILED(rc) && server ? server->Failure() : Result{0};
            return failure ? failure : rc;
        }

        auto rc = wait_rc == KERNELRESULT(TimedOut) ? progress->CheckCancelled() : wait_rc;
        if (R_SUCCEEDED(rc) && server) {
            rc = server->Failure();
        }
        if (R_FAILED(rc)) {
            log_write("[UPDATE] transfer stopped: 0x%X\n", rc);
            asyncResultCancel(a);
            asyncResultWait(a, 10 * SECOND);
            return rc;
        }

        s64 done{}, total{};
        if (sending) {
            NsSendApplicationProgress p{};
            if (R_SUCCEEDED(nsGetSendApplicationProgress(app_id, &p))) {
                done = p.current_size, total = p.total_size;
            }
        } else {
            NsReceiveApplicationProgress p{};
            if (R_SUCCEEDED(nsGetReceiveApplicationProgress(app_id, &p))) {
                done = p.current_size, total = p.total_size;
            }
        }
        if (total > 0) {
            meter.Update(done, total);
        }
    }
}

// ns IApplicationManagerInterface 2010. Not libnx's nsRequestReceiveApplication(): current firmware
// reads a 16 byte input, libnx sends 24 bytes with the address at another offset.
Result RequestReceive(AsyncResult* a, u32 address, u64 app_id, const MetaKey* keys, u32 count) {
    const struct {
        u8 storage;
        u8 reserved;
        u16 port;
        u32 address;
        u64 app_id;
    } in{static_cast<u8>(NcmStorageId_Any), 0, CONTENT_PORT, address, app_id};
    static_assert(sizeof(in) == 0x10);

    Service ns{};
    R_TRY(nsGetApplicationManagerInterface(&ns));
    ON_SCOPE_EXIT(serviceClose(&ns));

    *a = {};
    Handle event = INVALID_HANDLE;
    const auto rc = serviceDispatchIn(&ns, 2010, in,
        .buffer_attrs = { SfBufferAttr_HipcMapAlias | SfBufferAttr_In },
        .buffers = { { keys, count * sizeof(*keys) } },
        .out_num_objects = 1,
        .out_objects = &a->s,
        .out_handle_attrs = { SfOutHandleAttr_HipcCopy },
        .out_handles = &event,
    );
    if (R_SUCCEEDED(rc)) {
        eventLoadRemote(&a->event, event, false);
    }
    if (count > 0) {
        log_write("[UPDATE] receive %016lX (key %016lX v%u type 0x%X itype %u, count %u) from %s: 0x%X\n",
            app_id, keys[0].id, keys[0].version, keys[0].type, keys[0].install_type, count, AddressText(address).c_str(), rc);
    } else {
        log_write("[UPDATE] receive %016lX from %s: 0x%X\n", app_id, AddressText(address).c_str(), rc);
    }
    return rc;
}

// the update of this game installed here (0 = none); fails for a game this console does not know.
Result InstalledUpdate(u64 app_id, u32& version) {
    title::MetaEntries entries;
    R_TRY_RESULT(title::GetMetaEntries(app_id, entries), Result_UpdateGameUnknown);
    if (entries.empty()) {
        bool found = false;
        title::ForEachApplicationRecord([app_id, &found](std::span<const NsApplicationRecord> records) {
            if (found) {
                return;
            }
            for (const auto& rec : records) {
                if (rec.application_id == app_id) {
                    found = true;
                    return;
                }
            }
        });
        R_UNLESS(found, Result_UpdateGameUnknown);
    }
    version = 0;
    for (const auto& e : entries) {
        if (e.meta_type == NcmContentMetaType_Patch && e.storageID != NcmStorageId_None) {
            version = std::max(version, e.version); // an archived update is not installed
        }
    }
    R_SUCCEED();
}

// OfferFlag bits: whether the installed content says that the game has a separate Switch 2 version.
u8 Switch2Mark(u64 app_id) {
    u8 flags{};
    title::MetaEntries entries;
    title::GetMetaEntries(app_id, entries);
    for (const auto& e : entries) {
        if (e.storageID == NcmStorageId_None) {
            continue;
        }
        NcmContentMetaKey key{};
        key.id = e.application_id;
        key.version = e.version;
        key.type = e.meta_type;
        u8 attributes{};
        if (R_SUCCEEDED(ncmContentMetaDatabaseGetAttributes(&title::GetNcmDb(e.storageID), &key, &attributes))) {
            flags |= OfferFlag_MarkChecked;
            if (attributes & PROPER_PROGRAM_EXISTS) {
                flags |= OfferFlag_Marked;
            }
        }
    }
    return flags;
}

void FillOffer(Offer& o, u8 platform, u8 flags, u64 app_id, u32 version, const std::string& name) {
    std::memcpy(o.magic, "SBR3", 4);
    o.platform = platform;
    o.flags = flags;
    o.token = randomGet64() | 1;
    o.application_id = app_id;
    o.update_version = version;
    std::snprintf(o.display, sizeof(o.display), "v%u", version >> 16);
    std::snprintf(o.name, sizeof(o.name), "%s", name.c_str());
}

// waits for the receiving console, shows it the offer and waits for its user to agree.
Result Offered(ui::InstallProgress* progress, Session& s, const std::string& name) {
    const auto own = OwnAddress();
    R_UNLESS(own, Result_UpdateNoNetwork);
    const auto listener = Listen(OFFER_PORT);
    R_UNLESS(listener >= 0, Result_UpdatePeerLost);
    ON_SCOPE_EXIT(close(listener));

    const auto stop = [progress]() { return R_FAILED(progress->CheckCancelled()); };
    // a refusal, or a device that is not a console, goes back to waiting: only the user ends this.
    for (;;) {
        progress->SetInstallTitle(AddressText(own));
        progress->SetInstallTransfer("On the other console open Console Transfer → Receive game update → Wi-Fi. It finds this console by itself; if not, enter this address on it."_i18n);
        while (s.fd < 0) {
            R_TRY(progress->CheckCancelled());
            s.fd = Accept(listener, s.peer);
        }

        progress->SetInstallTitle(name + " → " + AddressText(s.peer));
        progress->SetInstallTransfer("Waiting for the other console to agree"_i18n);
        char answer{};
        if (Transfer(s.fd, &s.offer, sizeof(s.offer), true, stop) && Transfer(s.fd, &answer, 1, false, stop) && answer == 'R') {
            break;
        }
        close(s.fd);
        s.fd = -1;
    }
    log_write("[UPDATE] %s agreed to %016lX v%u\n", AddressText(s.peer).c_str(), s.offer.application_id, s.offer.update_version);
    progress->SetInstallTransfer("Sending the update"_i18n);
    R_SUCCEED();
}

// whether the offer fits this console, and what of the game is here.
Result CheckHere(Session& s) {
    const auto& o = s.offer;
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    R_UNLESS(o.platform != 2 || PLATFORM == 2, Result_UpdateWrongConsole);
    R_UNLESS(!title::IsHostGame(o.application_id), Result_UpdateGameRunning);
    R_TRY(InstalledUpdate(o.application_id, s.installed));
    s.not_advised = o.platform != PLATFORM && ((o.flags | Switch2Mark(o.application_id)) & OfferFlag_Marked);
    log_write("[UPDATE] local %016lX: installed v%u, not_advised %d\n", o.application_id, s.installed, s.not_advised ? 1 : 0);
    R_SUCCEED();
}

void Answer(Session& s, bool go) {
    char c = go ? 'G' : 'X';
    const auto until = Now() + 5 * SECOND;
    Transfer(s.fd, &c, 1, true, [until]() { return Now() > until; });
}

// true once the other Hub closed the status connection.
bool PeerGone(int fd) {
    char c{};
    const auto n = recv(fd, &c, 1, MSG_PEEK);
    return !n || (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK);
}

} // namespace

Session::~Session() {
    if (fd >= 0) {
        close(fd);
    }
}

Result OpenPackage(yati::source::Base* source, const yati::container::Collections& collections, const std::string& file_name, Package& out) {
    std::vector<Entry> entries;
    for (const auto& c : collections) {
        entries.push_back({c.name, c.offset, c.size});
    }

    std::string xml;
    if (const auto* e = FindXml(entries)) {
        xml.resize(e->size);
        R_TRY(source->Read2(xml.data(), e->offset, e->size));
    }
    const auto error = BuildPackage(entries, file_name, xml, out);
    log_write("[UPDATE] %s: %016lX v%u, %zu files, error %d\n", file_name.c_str(), out.key.id, out.key.version, out.contents.size(), static_cast<int>(error));
    switch (error) {
        case PackageError::None: break;
        case PackageError::NotAnUpdate: R_THROW(Result_UpdateFileUnsupported);
        case PackageError::Compressed: R_THROW(Result_UpdateFileCompressed);
        case PackageError::NoIdentity: R_THROW(Result_UpdateFileNoIdentity);
        case PackageError::MissingFiles: R_THROW(Result_UpdateFileIncomplete);
    }

    // the metadata nca is small (tens of KiB); its hash goes to the receiving system, and its first half
    // is its name, so a renamed or damaged file stops here.
    R_UNLESS(out.meta.size >= 0x400 && out.meta.size <= 1024 * 1024 * 16, Result_UpdateFileUnsupported);
    std::vector<u8> meta(out.meta.size);
    R_TRY(source->Read2(meta.data(), out.meta.offset, out.meta.size));
    if (!std::memcmp(meta.data() + 0x200, "NHR0", 4)) {
        out.platform = 2; // a Switch 2 header is plain here, a Switch 1 one is encrypted
    }
    sha256CalculateHash(out.meta_hash.data(), meta.data(), meta.size());
    R_UNLESS(!std::memcmp(out.meta_hash.data(), out.meta.id.data(), out.meta.id.size()), Result_YatiInvalidNcaSha256);
    R_SUCCEED();
}

Result SendInstalled(ui::InstallProgress* progress, u64 app_id, u32 version, const std::string& name) {
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    RequestServerStopper stopper;

    Session s;
    FillOffer(s.offer, PLATFORM, Switch2Mark(app_id), app_id, version, name);
    auto* records = reinterpret_cast<NsApplicationDeliveryInfo*>(s.offer.records);
    auto* keys = reinterpret_cast<NcmContentMetaKey*>(s.offer.keys);
    s32 record_count{}, key_count{};
    R_TRY(nsGetApplicationDeliveryInfo(records, MAX_RECORDS, app_id, 2, &record_count));
    R_TRY(nsListContentMetaKeyToDeliverApplication(keys, MAX_KEYS, 0, records, record_count, &key_count));
    s.offer.record_count = record_count;
    s.offer.key_count = key_count;
    R_UNLESS(CheckOffer(s.offer), Result_UpdateFileUnsupported);

    R_TRY(Offered(progress, s, name));

    AsyncResult a{};
    const auto rc = nsRequestSendApplication(&a, s.peer, CONTENT_PORT, app_id, keys, key_count);
    log_write("[UPDATE] send %016lX: 0x%X\n", app_id, rc);
    Answer(s, R_SUCCEEDED(rc));
    R_TRY(rc);
    ON_SCOPE_EXIT(asyncResultClose(&a));
    return WaitSystem(progress, &a, app_id, true);
}

Result SendFile(ui::InstallProgress* progress, yati::source::Base* source, const Package& package, const std::string& name) {
    Session s;
    FillOffer(s.offer, package.platform, OfferFlag_FromFile, package.AppId(), package.key.version, name);
    s.offer.key_count = 1;
    s.offer.keys[0] = package.key;
    R_TRY(Offered(progress, s, name));

    FileServer server{package, source, s.peer};
    const auto rc = server.Start();
    Answer(s, R_SUCCEEDED(rc));
    R_TRY(rc);

    Meter meter{progress};
    while (!server.Finished()) {
        R_TRY(progress->CheckCancelled());
        R_TRY(server.Failure());
        // the receiving Hub closes this connection only after its system is done or has failed
        if (PeerGone(s.fd)) {
            svcSleepThread(SECOND);
            R_UNLESS(server.Finished(), Result_UpdatePeerLost);
            break;
        }
        meter.Update(server.Served(), package.total);
        svcSleepThread(50'000'000);
    }
    R_SUCCEED();
}

Result Connect(ui::InstallProgress* progress, u32 ip, Session& s) {
    if (s.fd >= 0) {
        close(s.fd);
        s.fd = -1;
    }
    bool ok = false;
    ON_SCOPE_EXIT(if (!ok && s.fd >= 0) { close(s.fd); s.fd = -1; });

    const auto stop = [progress]() { return R_FAILED(progress->CheckCancelled()); };
    s.peer = ip;
    s.fd = socket(AF_INET, SOCK_STREAM, 0);
    R_UNLESS(s.fd >= 0, Result_UpdatePeerLost);
    SetNonBlocking(s.fd);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(ip);
    addr.sin_port = htons(OFFER_PORT);
    if (connect(s.fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) && errno != EINPROGRESS) {
        R_THROW(Result_UpdatePeerLost);
    }
    pollfd pfd{s.fd, POLLOUT, 0};
    for (const auto until = Now() + 10 * SECOND; !poll(&pfd, 1, 100);) {
        R_TRY(progress->CheckCancelled());
        R_UNLESS(Now() < until, Result_UpdatePeerLost);
    }
    int error{};
    socklen_t len = sizeof(error);
    getsockopt(s.fd, SOL_SOCKET, SO_ERROR, &error, &len);
    R_UNLESS(!error, Result_UpdatePeerLost);

    if (!Transfer(s.fd, &s.offer, sizeof(s.offer), false, stop)) {
        R_TRY(progress->CheckCancelled());
        R_THROW(Result_UpdatePeerLost);
    }
    R_UNLESS(CheckOffer(s.offer), Result_UpdateBadOffer);
    const auto& o = s.offer;
    log_write("[UPDATE] offer from %s: %016lX v%u platform %u flags 0x%X keys %u\n", AddressText(ip).c_str(), o.application_id, o.update_version, o.platform, o.flags, o.key_count);

    R_TRY(CheckHere(s));
    ok = true;
    R_SUCCEED();
}

Result Receive(ui::InstallProgress* progress, Session& s) {
    const auto& o = s.offer;
    const auto stop = [progress]() { return R_FAILED(progress->CheckCancelled()); };
    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    RequestServerStopper stopper;

    char ready = 'R', go{};
    if (!Transfer(s.fd, &ready, 1, true, stop) || !Transfer(s.fd, &go, 1, false, stop) || go != 'G') {
        R_TRY(progress->CheckCancelled());
        R_THROW(Result_UpdatePeerLost);
    }

    progress->SetInstallTransfer("Receiving the update"_i18n);
    AsyncResult a{};
    R_TRY(RequestReceive(&a, s.peer, o.application_id, o.keys, o.key_count));
    ON_SCOPE_EXIT(asyncResultClose(&a));
    R_TRY(WaitSystem(progress, &a, o.application_id, false));
    const auto rc = nsCommitReceiveApplication(o.application_id);
    log_write("[UPDATE] commit %016lX: 0x%X\n", o.application_id, rc);
    return rc;
}

Result DescribePackage(const Package& package, const std::string& name, Session& s) {
    FillOffer(s.offer, package.platform, OfferFlag_FromFile, package.AppId(), package.key.version, name);
    return CheckHere(s);
}

Result InstallHere(ui::InstallProgress* progress, yati::source::Base* source, const yati::container::Collections& collections, const std::string& file_name) {
    R_UNLESS(!source->IsStream(), Result_UpdateFileUnsupported); // the system asks for the files in its own order
    Package package;
    R_TRY(OpenPackage(source, collections, file_name, package));
    R_UNLESS(package.platform != 2 || PLATFORM == 2, Result_UpdateWrongConsole);
    const auto app_id = package.AppId();

    R_TRY(title::Init());
    ON_SCOPE_EXIT(title::Exit());
    R_UNLESS(!title::IsHostGame(app_id), Result_UpdateGameRunning);
    u32 installed{};
    R_TRY(InstalledUpdate(app_id, installed));
    if (installed >= package.key.version) {
        progress->OnInstallSkipped();
        R_SUCCEED();
    }
    const auto own = OwnAddress();
    R_UNLESS(own, Result_UpdateNoNetwork);

    App::SetAutoSleepDisabled(true); // sleep ends the system's transfer
    ON_SCOPE_EXIT(App::SetAutoSleepDisabled(false));
    RequestServerStopper stopper;
    FileServer server{package, source, own};
    R_TRY(server.Start());
    progress->SetInstallTransfer("Installing the update"_i18n);
    AsyncResult a{};
    R_TRY(RequestReceive(&a, own, app_id, &package.key, 1));
    ON_SCOPE_EXIT(asyncResultClose(&a));
    R_TRY(WaitSystem(progress, &a, app_id, false, &server));
    const auto rc = nsCommitReceiveApplication(app_id);
    log_write("[UPDATE] commit %016lX: 0x%X\n", app_id, rc);
    R_TRY(rc);
    progress->OnTitleInstalled(app_id);
    R_SUCCEED();
}

} // namespace sphaira::update_share
