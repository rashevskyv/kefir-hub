// The USB protocol was taken from Tinfoil, by Adubbz.
#if ENABLE_NETWORK_INSTALL

#include "usb/usb_uploader.hpp"
#include "usb/tinfoil.hpp"
#include "utils/thread.hpp"
#include "log.hpp"
#include "defines.hpp"

#include <algorithm>
#include <atomic>

namespace sphaira::usb::upload {
namespace {

namespace tinfoil = usb::tinfoil;

const UsbHsInterfaceFilter FILTER{
    .Flags = UsbHsInterfaceFilterFlags_idVendor |
             UsbHsInterfaceFilterFlags_idProduct |
             UsbHsInterfaceFilterFlags_bcdDevice_Min |
             UsbHsInterfaceFilterFlags_bcdDevice_Max |
             UsbHsInterfaceFilterFlags_bDeviceClass |
             UsbHsInterfaceFilterFlags_bDeviceSubClass |
             UsbHsInterfaceFilterFlags_bDeviceProtocol |
             UsbHsInterfaceFilterFlags_bInterfaceClass |
             UsbHsInterfaceFilterFlags_bInterfaceSubClass |
             UsbHsInterfaceFilterFlags_bInterfaceProtocol,
    .idVendor = 0x057e,
    .idProduct = 0x3000,
    .bcdDevice_Min = 0x0100,
    .bcdDevice_Max = 0x0100,
    .bDeviceClass = 0x00,
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bInterfaceClass = USB_CLASS_VENDOR_SPEC,
    .bInterfaceSubClass = USB_CLASS_VENDOR_SPEC,
    .bInterfaceProtocol = USB_CLASS_VENDOR_SPEC,
};

constexpr u8 INDEX = 0;

// how much is read from the card at a time; a multiple of every usb packet size, so that the receiver sees one
// unbroken transfer.
constexpr s64 PIECE = 1024 * 1024;
constexpr s64 SLOTS = 4;

} // namespace

Usb::Usb(u64 transfer_timeout) {
    m_usb = std::make_unique<usb::UsbHs>(INDEX, FILTER, transfer_timeout);
    m_usb->Init();
}

Usb::~Usb() {
}

Result Usb::WaitForConnection(u64 timeout, u8 flags, std::span<const std::string> names) {
    R_TRY(m_usb->IsUsbConnected(timeout));

    std::string names_list;
    for (auto& name : names) {
        names_list += name + '\n';
    }

    tinfoil::TUSHeader header{};
    header.magic = tinfoil::Magic_List0;
    header.nspListSize = names_list.length();
    header.flags = flags;

    // the magic goes as its own transfer, as PC hosts send it: a console that waits reads
    // exactly 4 bytes first, and one 16-byte transfer does not fit that read.
    R_TRY(m_usb->TransferAll(false, &header.magic, sizeof(header.magic), timeout));
    R_TRY(m_usb->TransferAll(false, &header.nspListSize, sizeof(header) - sizeof(header.magic), timeout));
    R_TRY(m_usb->TransferAll(false, names_list.data(), names_list.length(), timeout));

    R_SUCCEED();
}

Result Usb::PollCommands() {
    tinfoil::USBCmdHeader header;
    R_TRY(m_usb->TransferAll(true, &header, sizeof(header)));
    R_UNLESS(header.magic == tinfoil::Magic_Command0, Result_UsbUploadBadMagic);

    if (header.cmdId == tinfoil::USBCmdId::EXIT) {
        R_THROW(Result_UsbUploadExit);
    } else if (header.cmdId == tinfoil::USBCmdId::FILE_RANGE) {
        return FileRangeCmd(header.dataSize);
    } else {
        R_THROW(Result_UsbUploadBadCommand);
    }
}

Result Usb::FileRangeCmd(u64 data_size) {
    tinfoil::FileRangeCmdHeader header;
    R_TRY(m_usb->TransferAll(true, &header, sizeof(header)));

    std::string path(header.nspNameLen, '\0');
    R_TRY(m_usb->TransferAll(true, path.data(), header.nspNameLen));

    // send response header.
    R_TRY(m_usb->TransferAll(false, &header, sizeof(header)));

    // one thread reads the card while this one sends what is read. Both stop at the end of the request.
    const s64 size = header.size;
    const s64 pieces = (size + PIECE - 1) / PIECE;
    m_buf.resize(std::min(size, PIECE * SLOTS));

    const auto read_piece = [&](s64 i) -> Result {
        const auto want = std::min(PIECE, size - i * PIECE);
        // a piece goes out whole: a short one would end the transfer for the receiver.
        for (s64 got = 0; got < want;) {
            u64 bytes_read{};
            R_TRY(Read(path, m_buf.data() + i % SLOTS * PIECE + got, header.offset + i * PIECE + got, want - got, &bytes_read));
            R_UNLESS(bytes_read, Result_UsbEmptyTransferSize);
            got += bytes_read;
        }
        R_SUCCEED();
    };
    const auto send_piece = [&](s64 i) {
        return m_usb->TransferAll(false, m_buf.data() + i % SLOTS * PIECE, std::min(PIECE, size - i * PIECE));
    };

    if (pieces <= 1) {
        if (pieces) {
            R_TRY(read_piece(0));
            R_TRY(send_piece(0));
        }
        R_SUCCEED();
    }

    Semaphore empty, full;
    semaphoreInit(&empty, SLOTS);
    semaphoreInit(&full, 0);
    std::atomic_bool stop{};
    std::atomic<Result> read_rc{};
    utils::Async reader{[&] {
        for (s64 i = 0; i < pieces; i++) {
            semaphoreWait(&empty);
            if (stop) {
                return;
            }
            read_rc = read_piece(i);
            semaphoreSignal(&full);
            if (R_FAILED(read_rc)) {
                return;
            }
        }
    }};
    R_UNLESS(reader.Started(), Result_UsbUploadBadTransferSize);
    ON_SCOPE_EXIT({
        stop = true;
        semaphoreSignal(&empty);
        reader.WaitForExit();
    });

    for (s64 i = 0; i < pieces; i++) {
        semaphoreWait(&full);
        R_TRY(read_rc.load());
        R_TRY(send_piece(i));
        semaphoreSignal(&empty);
    }

    R_SUCCEED();
}

} // namespace sphaira::usb::upload

#endif
