#pragma once

#include <switch.h>
#include <ftpsrv.h>

namespace sphaira::ftpsrv {

struct FtpSocketFailure {
    const char* step{};
    int error{};
    Result result{};
};

auto StartFtpListener(const FtpSrvConfig& config) -> FtpSocketFailure;
auto PollFtpListener(bool& served) -> FtpSocketFailure;
void StopFtpListener();

} // namespace sphaira::ftpsrv
