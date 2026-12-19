#pragma once

// Error reports: an error box can send the error, the versions and the Hub log to the developer.
// The packet format is report_packet.hpp. Main thread only, except where a comment says otherwise.

#include <memory>
#include <source_location>
#include <string>
#include <switch.h>

namespace sphaira::report {

enum class Consent : int { Unasked = 0, Always = 1, Ask = 2, Never = 3 };

auto GetConsent() -> Consent; // any thread
void SetConsent(Consent mode);

// The report of one error box. The box and the request share it, so a box that closes while the
// request is in flight is no problem: the answer lands in the shared object.
struct Job;
using JobPtr = std::shared_ptr<Job>;

auto MakeJob(Result rc, const std::string& code_name, const std::string& module, const std::string& message, const std::source_location& loc) -> JobPtr;
// the box is on screen: asks for the consent once, or sends when the mode is Always
void OnShown(const JobPtr& job);
// X in the box: sends when the mode is Ask each time
void OnPress(const JobPtr& job);
// the help line of the box for the state of the report ("" when there is nothing to say)
auto StatusLine(const JobPtr& job) -> std::string;

// Settings item "Send error reports"
auto ConsentLabel() -> std::string;
void OpenConsentPicker();

} // namespace sphaira::report
