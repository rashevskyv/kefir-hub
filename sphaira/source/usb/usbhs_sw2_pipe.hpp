// The endpoint half of the usb:hs client of Switch 2: open, bind, move one batch, cancel. usbhs_sw2.cpp holds the
// drives and decides what an outcome means.
#pragma once

#include "usb/usbhs_sw2_wire.hpp"

#include <switch.h>

namespace sphaira::usbhs_sw2 {

struct Endpoint {
    Service s;
    u8* data;
    u8* reports; // one page, shared with the service
    TransferMemory tmem;
    bool tmem_made;
    Handle done;
    u32 transfer; // id of the last batch
    u32 running;  // its transfers without a report
    u8 address;
};

enum class Outcome {
    Done,
    Refused, // the service did not start the batch: nothing moved
    Stalled, // every transfer has its report and one has an error: nothing is left running
    Broken,  // no report in time, or what moved can't be trusted: only a reset of the device helps
};

// The next IPC call overwrites the reply.
Handle ReplyHandle();
// rc of a call that must return an object in the domain of `parent`.
Result CheckObject(const char* what, Result rc, Service& s, const Service& parent);
void CloseHandle(Handle& handle);

Result OpenEndpoint(Service& interface, Endpoint& e, const usb_endpoint_descriptor& desc);
// bind_refused: the service said no to the memory. Nothing is bound after that.
Result BindEndpoint(Endpoint& e, bool& bind_refused);
Outcome RunBatch(Endpoint& e, const Chunk& chunk, u32& moved, Result& rc);
void CancelEndpoint(Endpoint& e);
// false: a transfer could not be stopped, its memory is lost.
bool CloseEndpoint(Endpoint& e);

} // namespace sphaira::usbhs_sw2
