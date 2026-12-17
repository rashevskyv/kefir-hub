# libhaze patch recover: sections 21 to 27 (local abort re-enumerates MTP in device mode; host cancel
# drops the partial file; SendObjectPropList is logged; the class Cancel Request is honoured)

# Replace `old` with `new` in `file` unless `marker` (a string only the new shape has) is present.
function(haze_patch_once file marker old new label)
    if(NOT EXISTS "${file}")
        message(FATAL_ERROR "[libhaze-patch] ${file} not found")
    endif()
    file(READ "${file}" src)
    string(FIND "${src}" "${marker}" find_marker)
    if(NOT find_marker EQUAL -1)
        message(STATUS "[libhaze-patch] ${label} already patched")
        return()
    endif()
    string(FIND "${src}" "${old}" find_old)
    if(find_old EQUAL -1)
        message(FATAL_ERROR "[libhaze-patch] source does not match supported shape for ${label}")
    endif()
    string(REPLACE "${old}" "${new}" src "${src}")
    file(WRITE "${file}" "${src}")
    message(STATUS "[libhaze-patch] applied ${label}")
endfunction()

# --- 21. include/haze/console_main_loop.hpp : recover every broken transport ---
# SendObject resets the cancel flag in its scope exit, so IsCancelled() was always false here:
# the loop left the thread with usb:ds closed and the app handed the port to host mode.
haze_patch_once("include/haze/console_main_loop.hpp"
    "const bool local_cancel = ptp_responder.IsBroken();"
    "const bool local_cancel = ptp_responder.IsCancelled();"
    "/* sphaira: the transport only breaks on a local abort (cancel, failed install write). */\n                    const bool local_cancel = ptp_responder.IsBroken();"
    "console_main_loop.hpp broken-transport recovery")

# Exit() signals the stop event right after CancelTransfer(); the reactor has not seen it yet.
haze_patch_once("include/haze/console_main_loop.hpp"
    "waitSingle(waiterForUEvent(&m_cancel_event), 0)"
    "                    /* 5. Check stop request before loop re-enters Initialize. */\n                    if (m_event_reactor.GetResult() == haze::ResultStopRequested()) {"
    "                    /* 5. Check stop request before loop re-enters Initialize. */\n                    if (m_event_reactor.GetResult() == haze::ResultStopRequested() || R_SUCCEEDED(waitSingle(waiterForUEvent(&m_cancel_event), 0))) {"
    "console_main_loop.hpp stop check during recovery")

# --- 22. source/usb_session.cpp : 0x828C is the status of the URB we cancelled ourselves ---
haze_patch_once("source/usb_session.cpp"
    "res.GetValue() == 0x828C"
    "if (res == haze::ResultCancelled() || R_SUCCEEDED(res)) {"
    "/* sphaira: 0x828C reports the URB cancelled by usbDsEndpoint_Cancel above, which is what we asked for. */\n        if (res == haze::ResultCancelled() || R_SUCCEEDED(res) || res.GetValue() == 0x828C) {"
    "usb_session.cpp cancelled-urb status")

# --- 23. source/ptp_responder_ptp_operations.cpp : upgrade trees patched before the early-EOT check ---
# (fresh trees get it from ops_so_body_new_tail in patch_libhaze_cleanup.cmake)
haze_patch_once("source/ptp_responder_ptp_operations.cpp"
    "[LIBHAZE] host cancelled transfer"
    "            R_THROW(haze::ResultCancelled());\n        }\n\n        transfer_success = true;"
    "            R_THROW(haze::ResultCancelled());\n        }\n\n        /* sphaira: the host ended the data phase early (PC-side cancel); drop the partial file. */\n        if (has_known_size && offset < file_size) {\n            log_write(\"[LIBHAZE] host cancelled transfer: %s\\n\", obj->GetName());\n            R_RETURN(this->WriteResponse(PtpResponseCode_IncompleteTransfer));\n        }\n\n        transfer_success = true;"
    "ptp_responder_ptp_operations.cpp early-EOT abort")

# --- 24. source/ptp_responder_mtp_operations.cpp : log every SendObjectPropList (plan H3) ---
# A folder drop that "does nothing" left no trace; this names the object the host asked for.
haze_patch_once("source/ptp_responder_mtp_operations.cpp"
    "void log_write("
    "#include <haze/ptp_responder_types.hpp>\n\nnamespace haze {"
    "#include <haze/ptp_responder_types.hpp>\n\nextern \"C\" {\n    __attribute__((weak)) void log_write(const char* s, ...) {}\n}\n\nnamespace haze {"
    "ptp_responder_mtp_operations.cpp log_write declaration")

haze_patch_once("source/ptp_responder_mtp_operations.cpp"
    "[LIBHAZE] SendObjectPropList"
    "        /* sphaira: the storage root is the parent (no device-root routing). */"
    "        log_write(\"[LIBHAZE] SendObjectPropList storage=%08X parent=%08X format=%04X name=%s\\n\", storage_id, parent_object, format_code, m_buffers->filename_string_buffer);\n\n        /* sphaira: the storage root is the parent (no device-root routing). */"
    "ptp_responder_mtp_operations.cpp SendObjectPropList log")

# --- 25. host-side cancel: the class Cancel Request on the control endpoint (plan H2) ---
# Windows cancels a copy by (1) no longer sending data and (2) a Still Image class Cancel Request
# (0x64) on the control endpoint. libhaze never looked at the control endpoint, so SendObject kept
# waiting until Windows sent its NEXT command ~a minute later and swallowed that as file data.
# The bulk-out read now also waits on the interface setup event; a Cancel Request during an
# object transfer retires the pending read and reports the end of data (no response phase).
haze_patch_once("include/haze/usb_session.hpp"
    "HandleSetupPacket"
    "            Result CancelEndpoint(UsbSessionEndpoint ep, u32 urb_id);"
    "            Result CancelEndpoint(UsbSessionEndpoint ep, u32 urb_id);\n            Event *GetSetupEvent() const;\n            bool HandleSetupPacket();"
    "usb_session.hpp setup packet handling")

haze_patch_once("source/usb_session.cpp"
    "UsbSession::HandleSetupPacket"
    "        R_RETURN(res);\n    }\n\n}"
    "        R_RETURN(res);
    }

    extern \"C\" void log_write(const char* s, ...);

    Event *UsbSession::GetSetupEvent() const {
        return std::addressof(m_interface->SetupEvent);
    }

    /* sphaira: service a class request on the control endpoint. */
    /* Returns true when the host cancels (or resets) the transaction in progress. */
    bool UsbSession::HandleSetupPacket() {
        alignas(0x1000) static u8 ctrl_buffer[0x1000];
        struct { u8 bmRequestType; u8 bRequest; u16 wValue; u16 wIndex; u16 wLength; } setup = {};

        eventClear(std::addressof(m_interface->SetupEvent));
        const Result setup_rc = usbDsInterface_GetSetupPacket(m_interface, std::addressof(setup), sizeof(setup));
        if (R_FAILED(setup_rc)) {
            return false;
        }
        log_write(\"[LIBHAZE] setup packet: type=%02X request=%02X length=%u\\n\", setup.bmRequestType, setup.bRequest, setup.wLength);

        /* One stage of the control transfer: post it, wait (bounded) and harvest the report. */
        const auto stage = [&](bool in, u32 size) {
            u32 urb_id = 0;
            UsbDsReportData report;
            Event * const event = in ? std::addressof(m_interface->CtrlInCompletionEvent) : std::addressof(m_interface->CtrlOutCompletionEvent);
            const u32 post_value = in ? usbDsInterface_CtrlInPostBufferAsync(m_interface, ctrl_buffer, size, std::addressof(urb_id))
                                      : usbDsInterface_CtrlOutPostBufferAsync(m_interface, ctrl_buffer, size, std::addressof(urb_id));
            const Result post_rc = post_value;
            Result wait_rc = post_rc;
            if (R_SUCCEEDED(post_rc)) {
                wait_rc = eventWait(event, 1000000000ULL);
            }
            if (R_FAILED(wait_rc)) {
                log_write(\"[LIBHAZE] control %s stage failed: 0x%08X\\n\", in ? \"in\" : \"out\", wait_rc.GetValue());
                return;
            }
            eventClear(event);
            if (in) {
                usbDsInterface_GetCtrlInReportData(m_interface, std::addressof(report));
            } else {
                usbDsInterface_GetCtrlOutReportData(m_interface, std::addressof(report));
            }
        };

        /* USB Still Image class requests. */
        if (setup.bmRequestType == 0x21 && setup.bRequest == 0x64) {
            /* Cancel Request: cancellation code + transaction id, then the status stage. */
            stage(false, setup.wLength < sizeof(ctrl_buffer) ? setup.wLength : sizeof(ctrl_buffer));
            stage(true, 0);
            return true;
        }
        if (setup.bmRequestType == 0x21 && setup.bRequest == 0x66) {
            /* Device Reset Request: no data stage. */
            stage(true, 0);
            return true;
        }
        if (setup.bmRequestType == 0xA1 && setup.bRequest == 0x67) {
            /* Get Device Status: length 4, status OK (0x2001), then the status stage. */
            ctrl_buffer[0] = 4; ctrl_buffer[1] = 0; ctrl_buffer[2] = 0x01; ctrl_buffer[3] = 0x20;
            stage(true, 4);
            stage(false, 0);
            return false;
        }

        usbDsInterface_StallCtrl(m_interface);
        return false;
    }

}"
    "usb_session.cpp setup packet handling")

haze_patch_once("include/haze/async_usb_server.hpp"
    "ConsumeHostCancel"
    "            bool IsBroken() const { return m_broken.load(std::memory_order_acquire); }"
    "            bool IsBroken() const { return m_broken.load(std::memory_order_acquire); }
            /* sphaira: an object transfer is in its data phase / the host sent the class Cancel Request. */
            mutable std::atomic<bool> m_object_transfer{false};
            mutable std::atomic<bool> m_host_cancelled{false};
            void BeginObjectTransfer() const { SetCleanup(false); SetCancelled(false); m_host_cancelled.store(false); m_object_transfer.store(true); }
            void EndObjectTransfer() const { SetCleanup(false); SetCancelled(false); m_object_transfer.store(false); }
            bool ConsumeHostCancel() const { return m_host_cancelled.exchange(false); }"
    "async_usb_server.hpp host cancel state")

haze_patch_once("source/async_usb_server.cpp"
    "bool host_cancel = false;"
    "        Result wait_rc = ResultSuccess();"
    "        Result wait_rc = ResultSuccess();\n        bool host_cancel = false;"
    "async_usb_server.cpp host cancel flag")

haze_patch_once("source/async_usb_server.cpp"
    "g_usb_session.GetSetupEvent()"
    "                wait_rc = m_reactor->WaitForTimeout(std::addressof(waiter_idx), 1000000000ULL, waiterForEvent(g_usb_session.GetCompletionEvent(ep)));"
    "                wait_rc = m_reactor->WaitForTimeout(std::addressof(waiter_idx), 1000000000ULL, waiterForEvent(g_usb_session.GetCompletionEvent(ep)), waiterForEvent(g_usb_session.GetSetupEvent()));
                /* sphaira: a class request on the control endpoint; a Cancel Request ends an object transfer. */
                if (R_SUCCEEDED(wait_rc) && waiter_idx == 1) {
                    if (g_usb_session.HandleSetupPacket() && m_object_transfer.load(std::memory_order_acquire)) {
                        host_cancel = true;
                        break;
                    }
                    continue;
                }"
    "async_usb_server.cpp setup event wait")

haze_patch_once("source/async_usb_server.cpp"
    "if (host_cancel) {"
    "        /* sphaira: reap in-flight URB on cancel and immediately abort */"
    "        /* sphaira: the host cancelled the transaction: retire the pending read and report the end of data. */
        if (host_cancel) {
            g_usb_session.CancelEndpoint(ep, urb_id);
            m_host_cancelled.store(true, std::memory_order_release);
            *out_size_transferred = 0;
            R_SUCCEED();
        }

        /* sphaira: reap in-flight URB on cancel and immediately abort */"
    "async_usb_server.cpp host cancel end of data")

# SendObject side (fresh trees get both from ops_so_body_new_tail in patch_libhaze_cleanup.cmake).
haze_patch_once("source/ptp_responder_ptp_operations.cpp"
    "m_usb_server.BeginObjectTransfer();"
    "        m_usb_server.SetCleanup(false);\n        m_usb_server.SetCancelled(false);\n        ON_SCOPE_EXIT {\n            m_usb_server.SetCleanup(false);\n            m_usb_server.SetCancelled(false);\n        };"
    "        m_usb_server.BeginObjectTransfer();\n        ON_SCOPE_EXIT { m_usb_server.EndObjectTransfer(); };"
    "ptp_responder_ptp_operations.cpp object transfer scope")

haze_patch_once("source/ptp_responder_ptp_operations.cpp"
    "m_usb_server.ConsumeHostCancel()"
    "        /* sphaira: the host ended the data phase early (PC-side cancel); drop the partial file. */\n        if (has_known_size && offset < file_size) {\n            log_write(\"[LIBHAZE] host cancelled transfer: %s\\n\", obj->GetName());\n            R_RETURN(this->WriteResponse(PtpResponseCode_IncompleteTransfer));\n        }"
    "        /* sphaira: PC-side cancel: drop the partial file. A class Cancel Request has no response phase. */\n        if (has_known_size && offset < file_size) {\n            log_write(\"[LIBHAZE] host cancelled transfer: %s\\n\", obj->GetName());\n            R_SUCCEED_IF(m_usb_server.ConsumeHostCancel());\n            R_RETURN(this->WriteResponse(PtpResponseCode_IncompleteTransfer));\n        }"
    "ptp_responder_ptp_operations.cpp host cancel response")

# --- 26. a send (console -> PC) honours the class Cancel Request too ---
# The send waited for its bulk URB only: a Cancel Request that came while a file went to the PC was read
# after the file (both control stages timed out, log of 2026-11-10), and Windows dropped the device.
haze_patch_once("source/async_usb_server.cpp"
    "a send watches the control endpoint"
    "            wait_rc = m_reactor->WaitFor(std::addressof(waiter_idx), waiterForEvent(g_usb_session.GetCompletionEvent(ep)));"
    "            /* sphaira: a send watches the control endpoint too; a Cancel / Device Reset Request ends it. */
            while (true) {
                wait_rc = m_reactor->WaitFor(std::addressof(waiter_idx), waiterForEvent(g_usb_session.GetCompletionEvent(ep)), waiterForEvent(g_usb_session.GetSetupEvent()));
                if (R_FAILED(wait_rc) || waiter_idx != 1) {
                    break;
                }
                if (g_usb_session.HandleSetupPacket()) {
                    host_cancel = true;
                    break;
                }
            }"
    "async_usb_server.cpp setup event wait on send")

haze_patch_once("source/async_usb_server.cpp"
    "R_UNLESS(read, haze::ResultCancelled());"
    "            m_host_cancelled.store(true, std::memory_order_release);\n            *out_size_transferred = 0;\n            R_SUCCEED();"
    "            m_host_cancelled.store(true, std::memory_order_release);\n            /* sphaira: a cancelled send ends the operation; a cancelled receive reports the end of data. */\n            R_UNLESS(read, haze::ResultCancelled());\n            *out_size_transferred = 0;\n            R_SUCCEED();"
    "async_usb_server.cpp host cancel ends a send")

haze_patch_once("source/ptp_responder.cpp"
    "m_usb_server.ConsumeHostCancel()"
    "                const Result resp_rc = this->WriteResponse(PtpResponseCode_TransactionCanceled);"
    "                /* sphaira: the host's class Cancel Request ended a send: it has no response phase. */
                if (m_usb_server.ConsumeHostCancel()) {
                    log_write(\"[LIBHAZE] host cancelled the transaction\\n\");
                    R_SUCCEED();
                }
                const Result resp_rc = this->WriteResponse(PtpResponseCode_TransactionCanceled);"
    "ptp_responder.cpp host cancel of a send")

# the Switch 2 build names itself "Nintendo Switch 2" to the PC (USB product string and MTP device model)
haze_patch_once("source/usb_session.cpp"
    "\"Nintendo Switch 2\""
    "R_TRY(usbDsAddUsbStringDescriptor(std::addressof(iProduct), \"Nintendo Switch\"));"
    "#ifdef __SWITCH2__\n            R_TRY(usbDsAddUsbStringDescriptor(std::addressof(iProduct), \"Nintendo Switch 2\"));\n#else\n            R_TRY(usbDsAddUsbStringDescriptor(std::addressof(iProduct), \"Nintendo Switch\"));\n#endif"
    "usb_session.cpp Switch 2 product name")

haze_patch_once("include/haze/ptp_responder_types.hpp"
    "\"Nintendo Switch 2\""
    "    constexpr auto MtpDeviceModel          = \"Nintendo Switch\";"
    "#ifdef __SWITCH2__\n    constexpr auto MtpDeviceModel          = \"Nintendo Switch 2\";\n#else\n    constexpr auto MtpDeviceModel          = \"Nintendo Switch\";\n#endif"
    "ptp_responder_types.hpp Switch 2 model name")

# --- 27. SendObjectInfo (PTP path) creates a file of 4 GiB or more as BigFile ---
# object_compressed_size is 0xFFFFFFFF for 4 GiB and above (or unknown). FAT32 needs the BigFile create
# option for such a file, else the create fails. The size stays 0: the stream install takes it as unknown.
haze_patch_once("source/ptp_responder_ptp_operations.cpp"
    "sphaira: a file of 4 GiB or more needs BigFile"
    "            R_TRY(Fs(obj).CreateFile(obj->GetName(), 0, 0));\n            WriteCallbackFile(CallbackType_CreateFile, obj->GetName());"
    "            /* sphaira: a file of 4 GiB or more needs BigFile on FAT32 (the size field reads 0xFFFFFFFF). */\n            R_TRY(Fs(obj).CreateFile(obj->GetName(), 0, info.object_compressed_size == 0xFFFFFFFFU ? FsCreateOption_BigFile : 0));\n            WriteCallbackFile(CallbackType_CreateFile, obj->GetName());"
    "ptp_responder_ptp_operations.cpp SendObjectInfo BigFile")

# --- 28. object heap grows on demand (Fire 1.1.4, libhaze 967e8560) ---
# Two fixed blocks ran out at about 28000 objects and closed the session on a large SD card.
# The first block is allocated at start, a new one when the current block is full.
haze_patch_once("include/haze/ptp_object_heap.hpp"
    "sphaira: the heap grows block by block"
    [==[            static constexpr size_t NumHeapBlocks = 2;
        private:
            void *m_heap_blocks[NumHeapBlocks];
            void *m_next_address;
            u32 m_heap_block_size;
            u32 m_current_heap_block;
        public:
            constexpr explicit PtpObjectHeap() : m_heap_blocks(), m_next_address(), m_heap_block_size(), m_current_heap_block() { /* ... */ }

            void Initialize();
            void Finalize();
        public:
            constexpr size_t GetTotalSize() const {
                return m_heap_block_size * NumHeapBlocks;
            }

            constexpr size_t GetUsedSize() const {
                return (m_heap_block_size * m_current_heap_block) + this->GetNextAddress() - this->GetFirstAddress();
            }
        private:]==]
    [==[            /* sphaira: the heap grows block by block (a block is allocated when the current one is full). */
            static constexpr size_t MaxHeapBlocks = 64;
        private:
            void *m_heap_blocks[MaxHeapBlocks];
            void *m_next_address;
            u32 m_heap_block_size;
            u32 m_current_heap_block;
            u32 m_num_heap_blocks;
            u32 m_max_heap_blocks;
        public:
            constexpr explicit PtpObjectHeap() : m_heap_blocks(), m_next_address(), m_heap_block_size(), m_current_heap_block(), m_num_heap_blocks(), m_max_heap_blocks() { /* ... */ }

            void Initialize();
            void Finalize();
        private:]==]
    "ptp_object_heap.hpp growing block list")

haze_patch_once("include/haze/ptp_object_heap.hpp"
    "            bool AdvanceToNextBlock();"
    [==[            constexpr bool AdvanceToNextBlock() {
                if (m_current_heap_block < NumHeapBlocks - 1) {
                    m_next_address = m_heap_blocks[++m_current_heap_block];
                    return true;
                }

                return false;
            }]==]
    "            bool AdvanceToNextBlock();"
    "ptp_object_heap.hpp AdvanceToNextBlock declaration")

haze_patch_once("include/haze/ptp_object_heap.hpp"
    "            T *Allocate(size_t n) {\n                /* Check for overflow in alignment. */"
    "            constexpr T *Allocate(size_t n) {"
    "            T *Allocate(size_t n) {"
    "ptp_object_heap.hpp Allocate is not constexpr")

haze_patch_once("source/ptp_object_heap.cpp"
    "sphaira: blocks are allocated as needed"
    "        static constexpr u32 MaxHeapBlock = 20_MB;"
    "        /* sphaira: blocks are allocated as needed, up to 64 MB in applet mode and 256 MB otherwise. */\n        static constexpr u32 HeapBlock = 4_MB;\n        static constexpr u32 AppletHeapBlock = 1_MB;\n        static constexpr u32 ApplicationMaxHeapBlocks = 64;\n        static constexpr u32 AppletMaxHeapBlocks = 64;"
    "ptp_object_heap.cpp block sizes")

haze_patch_once("source/ptp_object_heap.cpp"
    "m_num_heap_blocks = 1;"
    [==[        m_heap_block_size = mem_used / NumHeapBlocks;
        HAZE_ASSERT(m_heap_block_size > 0);

        /* Allocate the memory. */
        m_heap_block_size = std::min(MaxHeapBlock, m_heap_block_size);
        for (size_t i = 0; i < NumHeapBlocks; i++) {
            m_heap_blocks[i] = std::malloc(m_heap_block_size);
            HAZE_ASSERT(m_heap_blocks[i] != nullptr);
        }]==]
    [==[        m_heap_block_size = mem_used / 2;
        HAZE_ASSERT(m_heap_block_size > 0);

        /* Allocate the first block, the others follow when it is full. */
        const auto applet_type = appletGetAppletType();
        const bool is_application = applet_type == AppletType_Application || applet_type == AppletType_SystemApplication;
        m_heap_block_size = std::min(is_application ? HeapBlock : AppletHeapBlock, m_heap_block_size);
        m_max_heap_blocks = is_application ? ApplicationMaxHeapBlocks : AppletMaxHeapBlocks;
        m_heap_blocks[0] = std::malloc(m_heap_block_size);
        HAZE_ASSERT(m_heap_blocks[0] != nullptr);
        m_num_heap_blocks = 1;
        m_current_heap_block = 0;]==]
    "ptp_object_heap.cpp first block")

haze_patch_once("source/ptp_object_heap.cpp"
    "bool PtpObjectHeap::AdvanceToNextBlock()"
    "    void PtpObjectHeap::Finalize() {"
    [==[    bool PtpObjectHeap::AdvanceToNextBlock() {
        if (m_current_heap_block + 1 >= m_max_heap_blocks) {
            return false;
        }

        void *block = std::malloc(m_heap_block_size);
        if (block == nullptr) {
            return false;
        }

        m_current_heap_block++;
        m_heap_blocks[m_current_heap_block] = block;
        m_num_heap_blocks = m_current_heap_block + 1;
        m_next_address = block;
        return true;
    }

    void PtpObjectHeap::Finalize() {]==]
    "ptp_object_heap.cpp AdvanceToNextBlock")

haze_patch_once("source/ptp_object_heap.cpp"
    "i < m_num_heap_blocks"
    [==[        for (size_t i = 0; i < NumHeapBlocks; i++) {
            std::free(m_heap_blocks[i]);
            m_heap_blocks[i] = nullptr;
        }

        m_next_address       = nullptr;
        m_heap_block_size    = 0;
        m_current_heap_block = 0;]==]
    [==[        for (size_t i = 0; i < m_num_heap_blocks; i++) {
            std::free(m_heap_blocks[i]);
            m_heap_blocks[i] = nullptr;
        }

        m_next_address       = nullptr;
        m_heap_block_size    = 0;
        m_current_heap_block = 0;
        m_num_heap_blocks    = 0;]==]
    "ptp_object_heap.cpp Finalize")

# --- 29. a renamed or deleted folder keeps its children in step (Fire 1.1.4, libhaze db18071c) ---
# Children of a renamed folder kept the old path; they are renamed with the same handles, and
# unregistered when the folder is deleted. A case-only rename registered a freed object again.
haze_patch_once("include/haze/ptp_object_database.hpp"
    "void RenameChildren("
    "            Result CreateAndRegisterObjectId(const char *parent_name, const char *name, u32 parent_id, u32 storage_id, u32 *out_object_id);"
    [==[            Result CreateAndRegisterObjectId(const char *parent_name, const char *name, u32 parent_id, u32 storage_id, u32 *out_object_id);

            /* sphaira: renames the children of a renamed folder, keeping their IDs. */
            void RenameChildren(const char *old_name, const char *new_name);

            /* sphaira: unregisters the children of a deleted folder. */
            void UnregisterChildren(const char *name);]==]
    "ptp_object_database.hpp child functions")

haze_patch_once("source/ptp_object_database.cpp"
    "PtpObjectDatabase::RenameChildren"
    "    PtpObject *PtpObjectDatabase::GetObjectById(u32 object_id) {"
    [==[    void PtpObjectDatabase::RenameChildren(const char *old_name, const char *new_name) {
        /* Children share the folder's prefix, so they are adjacent in the name tree. */
        const size_t old_name_len = util::Strlen(old_name);
        std::string prefix{old_name};
        prefix += '/';

        std::vector<PtpObject *> children;
        for (auto it = m_name_tree.nfind_key(prefix.c_str()); it != m_name_tree.end(); ++it) {
            if (strncasecmp(it->GetName(), prefix.c_str(), prefix.size())) {
                break;
            }
            children.push_back(std::addressof(*it));
        }

        for (auto *child : children) {
            const u32 object_id = child->GetObjectId();
            this->UnregisterObject(child);

            /* Out of memory: the host finds it again when listing the folder. */
            PtpObject *renamed;
            if (R_FAILED(this->CreateOrFindObject(new_name, child->GetName() + old_name_len + 1, child->GetParentId(), child->GetStorageId(), std::addressof(renamed)))) {
                continue;
            }
            if (renamed->GetIsRegistered()) {
                this->UnregisterObject(renamed);
            }
            this->RegisterObject(renamed, object_id);
        }
    }

    void PtpObjectDatabase::UnregisterChildren(const char *name) {
        std::string prefix{name};
        prefix += '/';

        std::vector<PtpObject *> children;
        for (auto it = m_name_tree.nfind_key(prefix.c_str()); it != m_name_tree.end(); ++it) {
            if (strncasecmp(it->GetName(), prefix.c_str(), prefix.size())) {
                break;
            }
            children.push_back(std::addressof(*it));
        }

        for (auto *child : children) {
            this->UnregisterObject(child);
        }
    }

    PtpObject *PtpObjectDatabase::GetObjectById(u32 object_id) {]==]
    "ptp_object_database.cpp child functions")

haze_patch_once("source/ptp_object_database.cpp"
    "#include <string>"
    "#include <haze.hpp>\n"
    "#include <haze.hpp>\n#include <string>\n#include <vector>\n#include <strings.h>\n"
    "ptp_object_database.cpp includes")

# the old object leaves the database first, so a case-only rename does not find it again
haze_patch_once("source/ptp_responder_mtp_operations.cpp"
    "auto restore_guard = SCOPE_GUARD"
    "        /* Add a new object in the database with the new name. */\n        PtpObject *newobj;\n        {\n            /* Find the last path separator"
    [==[        /* sphaira: unregister the old object first, so that a case-only rename does not find it. */
        m_object_database.UnregisterObject(obj);
        auto restore_guard = SCOPE_GUARD { m_object_database.RegisterObject(obj, object_id); };

        /* Add a new object in the database with the new name. */
        PtpObject *newobj;
        {
            /* Find the last path separator]==]
    "ptp_responder_mtp_operations.cpp rename unregisters the old object")

haze_patch_once("source/ptp_responder_mtp_operations.cpp"
    "        FsDirEntryType entry_type;\n        {\n            /* Ensure we maintain a clean state on failure. */"
    [==[        {
            /* Ensure we maintain a clean state on failure. */
            ON_RESULT_FAILURE {
                if (!newobj->GetIsRegistered()) {
                    /* Only delete if the object was not registered. */
                    /* Otherwise, we would remove an object that still exists. */
                    m_object_database.DeleteObject(newobj);
                }
            };

            /* Get the old object type. */
            FsDirEntryType entry_type;
            R_TRY(Fs(obj).GetEntryType(obj->GetName(), std::addressof(entry_type)));]==]
    [==[        FsDirEntryType entry_type;
        {
            /* Ensure we maintain a clean state on failure. */
            ON_RESULT_FAILURE {
                if (!newobj->GetIsRegistered()) {
                    /* Only delete if the object was not registered. */
                    /* Otherwise, we would remove an object that still exists. */
                    m_object_database.DeleteObject(newobj);
                }
            };

            /* Get the old object type. */
            R_TRY(Fs(obj).GetEntryType(obj->GetName(), std::addressof(entry_type)));]==]
    "ptp_responder_mtp_operations.cpp rename entry type scope")

haze_patch_once("source/ptp_responder_mtp_operations.cpp"
    "restore_guard.Cancel();"
    [==[        /* Unregister and free the old object. */
        m_object_database.DeleteObject(obj);

        /* Register the new object. */
        m_object_database.RegisterObject(newobj, object_id);]==]
    [==[        restore_guard.Cancel();

        /* sphaira: the children of a renamed folder follow it, keeping their handles. */
        if (entry_type == FsDirEntryType_Dir) {
            m_object_database.RenameChildren(obj->GetName(), newobj->GetName());
        }

        /* Free the old object (it is unregistered already). */
        m_object_database.DeleteObject(obj);

        /* Register the new object, replacing a stale one of that name. */
        if (newobj->GetIsRegistered()) {
            m_object_database.UnregisterObject(newobj);
        }
        m_object_database.RegisterObject(newobj, object_id);]==]
    "ptp_responder_mtp_operations.cpp rename children")

haze_patch_once("source/ptp_responder_ptp_operations.cpp"
    "m_object_database.UnregisterChildren("
    "        /* Remove the object from the database. */\n        m_object_database.DeleteObject(obj);"
    "        /* sphaira: remove the object and its children from the database. */\n        if (entry_type == FsDirEntryType_Dir) {\n            m_object_database.UnregisterChildren(obj->GetName());\n        }\n        m_object_database.DeleteObject(obj);"
    "ptp_responder_ptp_operations.cpp delete children")
