#pragma once

#include "ui/widget.hpp"
#include "report/report.hpp"
#include <optional>
#include <source_location>

namespace sphaira::ui {

// symbolic name for a module ("Fs", "Ncm"), or nullptr when unknown.
auto GetResultModuleName(Result rc) -> const char*;
// symbolic name for a result ("FsError_PathNotFound"), or "" when unknown.
auto GetResultCodeName(Result rc) -> const char*;
// translated, human-readable explanation of a result, or "" when there is none.
auto GetResultDescription(Result rc) -> std::string;
// the "0x%08X" form used wherever a raw result is shown to the user.
auto FormatResult(Result rc) -> std::string;
// true when this error should send an automatic report.
auto ShouldShowIssue(std::optional<Result> rc) -> bool;
// true while an ErrorBox exists (pushed or about to be). Any thread.
auto ErrorBoxShown() -> bool;

class ErrorBox final : public Widget {
public:
    // `loc`: the call site, sent with an error report. An empty location sends the report without `site`.
    ErrorBox(Result code, const std::string& message, std::source_location loc = {});
    ErrorBox(const std::string& message);
    ~ErrorBox() override;

    auto Update(Controller* controller, TouchInfo* touch) -> void override;
    auto Draw(NVGcontext* vg, Theme* theme) -> void override;
    auto IsModal() const -> bool override { return true; }
    auto GetOpenStyle() const -> OpenStyle override { return OpenStyle::Dialog; }

private:
    std::optional<Result> m_code{};
    std::string m_message{};
    std::string m_code_message{};
    std::string m_code_module{};
    report::JobPtr m_report{}; // only for errors that send a report
    Vec4 m_ok_box{}; // set by Draw, the box height depends on the text
    bool m_shown{};
};

} // namespace sphaira::ui
