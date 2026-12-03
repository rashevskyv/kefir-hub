#if ENABLE_NETWORK_INSTALL

#include "usb/usb_dumper.hpp"
#include "usb/usb_api.hpp"
#include "defines.hpp"

namespace sphaira::usb::dump {

using namespace usb::api;

Usb::Usb(u64 transfer_timeout) {
    m_usb = std::make_unique<usb::UsbDs>(transfer_timeout);
    m_open_result = m_usb->Init();
}

Usb::~Usb() {
    if (m_was_connected && R_SUCCEEDED(m_usb->IsUsbConnected(0))) {
        const auto packet = SendPacket::Build(CMD_QUIT);
        SendAndVerify(&packet, sizeof(packet), 1e+9);
    }
}

Result Usb::WaitForConnection(std::string_view path, s64 file_size, u64 timeout) {
    m_was_connected = false;
    m_skipped = false;

    R_TRY(m_open_result);
    // `timeout` bounds only the wait for the pc: once a packet is out, a retry would desync the protocol.
    R_TRY(m_usb->IsUsbConnected(timeout));

    // the size goes as two halves: arg4 low, arg5 high.
    const u64 size = file_size > 0 ? file_size : 0;
    const auto packet = SendPacket::Build(CMD_EXPORT, path.length(), size & 0xFFFFFFFF, size >> 32);
    R_TRY(SendAndVerify(&packet, sizeof(packet), m_usb->GetTransferTimeout()));

    // the pc sets the skip flag when it already has this file.
    ResultPacket result{};
    R_TRY(SendAndVerify(path.data(), path.length(), m_usb->GetTransferTimeout(), &result));
    m_skipped = result.IsSkip();

    m_was_connected = true;
    R_SUCCEED();
}

Result Usb::CloseFile() {
    const auto packet = SendDataPacket::Build(0, 0, 0);
    return SendAndVerify(&packet, sizeof(packet), m_usb->GetTransferTimeout());
}

Result Usb::Write(const void* buf, u64 off, u32 size) {
    const auto packet = SendDataPacket::Build(off, size, crc32cCalculate(buf, size));
    R_TRY(SendAndVerify(&packet, sizeof(packet), m_usb->GetTransferTimeout()));
    return SendAndVerify(buf, size, m_usb->GetTransferTimeout());
}

// casts away const: the buffer is only sent, never changed.
Result Usb::SendAndVerify(const void* data, u32 size, u64 timeout, ResultPacket* out) {
    R_TRY(m_usb->TransferAll(false, const_cast<void*>(data), size, timeout));

    ResultPacket result{};
    R_TRY(m_usb->TransferAll(true, &result, sizeof(result), timeout));
    R_TRY(result.Verify());

    if (out) {
        *out = result;
    }
    R_SUCCEED();
}

} // namespace sphaira::usb::dump

#endif // ENABLE_NETWORK_INSTALL
