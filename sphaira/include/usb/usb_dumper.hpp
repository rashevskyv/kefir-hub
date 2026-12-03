#pragma once

#include "usb/usbds.hpp"
#include "usb/usb_api.hpp"

#include <memory>
#include <string_view>
#include <switch.h>

namespace sphaira::usb::dump {

// the console side of the usb export to a pc (tools/usb_export.py).
struct Usb {
    explicit Usb(u64 transfer_timeout);
    ~Usb();

    Result Write(const void* buf, u64 off, u32 size);

    // waits for the pc and announces one file. file_size lets the pc check it got all of it; 0 if unknown.
    Result WaitForConnection(std::string_view path, s64 file_size, u64 timeout);

    // the pc already has the file announced last: it must not be written, and CloseFile must not be called.
    auto WasSkipped() const {
        return m_skipped;
    }

    Result CloseFile();

    auto GetOpenResult() const {
        return m_open_result;
    }

    auto GetCancelEvent() {
        return m_usb->GetCancelEvent();
    }

private:
    Result SendAndVerify(const void* data, u32 size, u64 timeout, api::ResultPacket* out = nullptr);

private:
    std::unique_ptr<usb::UsbDs> m_usb{};
    Result m_open_result{};
    bool m_was_connected{};
    bool m_skipped{};
};

} // namespace sphaira::usb::dump
