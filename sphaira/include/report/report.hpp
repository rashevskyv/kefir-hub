#pragma once

// Error reports: an error box can send the error, the versions and the Hub log to the developer.
// The packet format is report_packet.hpp. Main thread only, except where a comment says otherwise.

#include <functional>
#include <memory>
#include <source_location>
#include <string>
#include <switch.h>

namespace sphaira::report {

// Setting "Send error reports" shows the inverse of config.ini [report] disabled (default 0 = reports are sent)
auto IsDisabled() -> bool; // any thread
void SetDisabled(bool disabled);

// The report of one error box. The box and the request share it, so a box that closes while the
// request is in flight is no problem: the answer lands in the shared object.
// One send per error (fingerprint) per Hub session: a later box for the same error shares the first job.
struct Job;
using JobPtr = std::shared_ptr<Job>;

auto MakeJob(Result rc, const std::string& code_name, const std::string& module, const std::string& message, const std::source_location& loc) -> JobPtr;
// the box is on screen: sends the report by itself unless disabled. When this error was already
// sent in this session, `job` is replaced by the job of the first box (main thread).
void OnShown(JobPtr& job);
// the help line of the box: only the "sent" or "fixed in" notice, "" otherwise (sending, failed, disabled)
auto StatusLine(const JobPtr& job) -> std::string;

// A message the user agreed to send to the developer, with the versions and without the log. Works with the error
// reports off. `done` gets the id of the report, or an empty one when it was not sent; main thread.
void SendNote(const std::string& note, std::function<void(const std::string& id)> done);

} // namespace sphaira::report
