#pragma once

#include "ui/menus/menu_base.hpp"
#include "ui/scrollable_text.hpp"
#include "ui/scrolling_text.hpp"
#include "ui/nvg_util.hpp"
#include "ui/list.hpp"
#include "fs.hpp"
#include "text_helper.hpp"
#include "text_search.hpp"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace sphaira::ui {
class Sidebar;
}

namespace sphaira::ui::menu::fileview {

enum class TextMode {
    View,
    Edit,
    Hex, // read only, 16 bytes per row, any file type
};

struct Menu final : MenuBase {
    Menu(const fs::FsPath& path);
    Menu(fs::Fs* fs, const fs::FsPath& path, TextMode mode = TextMode::View, bool writable = false);
    Menu(const fs::FsPath& path, std::vector<fs::FsPath> image_paths, s64 image_index, std::vector<std::string> image_titles = {});
    ~Menu();

    auto GetShortTitle() const -> const char* override { return "File"; };
    void Update(Controller* controller, TouchInfo* touch) override;
    void Draw(NVGcontext* vg, Theme* theme) override;
    void OnFocusGained() override;
    void QueueRemoteEdit() { m_pending_remote_edit = true; }
    void SetImagePickCallback(std::function<bool(const fs::FsPath&)> cb);

    // standard chrome is drawn in normal (non-fullscreen) mode, and hidden in fullscreen.
    auto WantsChrome() const -> bool override {
        return !m_fullscreen;
    }

private:
    void LoadCurrentFile();
    void LoadTextFile();
    void LoadImageFile();

    // text editing. only enabled for files small enough to hold in memory as
    // lines, see EDIT_MAX_SIZE - anything larger stays the read only view.
    void DrawText(NVGcontext* vg, Theme* theme);
    void UpdateText(Controller* controller, TouchInfo* touch);
    void ShowLineActions();
    void EditLine();
    void InsertLine();
    void DeleteLine();
    void JoinLine();
    void GoToLine();
    // search in the lines (not in a streamed file): Y asks for the words, X / the options go on to the next match.
    void Search();
    void FindMatch(bool forward);
    void SetupSearchActions();
    void AddSearchOptions(Sidebar* options);
    auto CanSearch() const -> bool { return m_text_list && !m_is_streamed && m_mode != TextMode::Hex && !m_lines.empty(); }
    auto SearchHeading() const -> std::string;
    void StartRangeSelection();
    void FinishRangeSelection();
    void CancelRangeSelection();
    void ClearRangeSelection();
    void StartAdjustRange();
    void FinishAdjustRange();
    void CancelAdjustRange();
    void NudgeRangeTop(s64 delta);
    void NudgeRangeBottom(s64 delta);
    void UpdateAdjustRange(Controller* controller);
    void CopySelection();
    void CutSelection();
    void PasteBelow();
    void PasteFromDevice();
    void InsertSnippet(const std::string& text, s64 insert_at);
    void CommentSelection();
    void UncommentSelection();
    auto HasSelection() const -> bool;
    auto GetTargetRange() const -> std::pair<s64, s64>;
    void SetupViewActions();
    void SetupEditActions();
    auto TryToggleLine(s64 index) -> bool;
    void SwitchToEditMode();
    void SwitchToViewMode();
    void DisplayTextOptions();
    void EditOnDevice();
    void ApplyRemoteText(const std::string& text);
    void PushUndo();
    void Undo();
    void Redo();
    auto SaveText() -> bool;
    void PromptTextExit();
    void UpdateTextSubHeading();
    auto BuildText() const -> std::string;
    void PageUp(s64 count);
    void PageDown(s64 count);
    void LineUp();
    void LineDown();
    void ZoomText(float delta);
    void LoadPage(s64 page_idx);
    void PreloadPages();
    void RecreateList();
    void FreeImage();
    void ResetImageView();
    void UpdateImageAAction();
    void NextImage(s64 direction);
    void RotateImage(s64 direction);
    void ToggleFullscreen();
    void UpdateFullscreenAction();
    void UpdateImageSubHeading();
    void ToggleCurrentSelection();
    auto IsMarkRow() -> bool override { return std::ranges::any_of(m_image_selected, [](u8 m) { return m; }); }
    void InvertSelection();
    void DisplayImageOptions();
    void DeleteImages();
    void ZipImages(fs::FsPath zip_path);
    void CreateSwitchTheme();
    void RemoveDeletedImages(const std::vector<s64>& indices);
    auto GetDisplayName() const -> std::string;
    auto GetSelectedCount() const -> size_t;
    auto GetTargetIndices() const -> std::vector<s64>;
    auto GetTargetPaths() const -> std::vector<fs::FsPath>;
    auto CurrentImageSelected() const -> bool;

private:
    fs::FsPath m_path;
    std::vector<fs::FsPath> m_image_paths{};
    std::vector<std::string> m_image_titles{};
    std::vector<u8> m_image_selected{}; // X / Y marks (ui/marks.hpp), one per image
    s64 m_image_index{};
    fs::FsNativeSd m_sd_fs{};
    fs::Fs* m_fs{&m_sd_fs};
    fs::File m_file{};
    s64 m_file_size{};
    s64 m_file_offset{};

    TextMode m_mode{TextMode::View};
    bool m_writable{false};
    Result m_load_result{0};
    bool m_load_failed{false};
    std::string m_saved_text{};
    bool m_is_streamed{false};

    s64 m_last_tapped_row{-1};
    u64 m_last_tap_time{0};

    // reading a file in as lines costs roughly its size in ram twice over once
    // an undo snapshot exists, so past this the viewer stays read only.
    static constexpr s64 EDIT_MAX_SIZE = 4 * 1024 * 1024;

    std::unique_ptr<ScrollableText> m_scroll_text{};
    std::unique_ptr<List> m_text_list{};
    ScrollingText m_line_scroll{};
    std::vector<std::string> m_lines{};
    std::vector<std::vector<std::string>> m_undo{};
    std::vector<std::vector<std::string>> m_redo{};
    // whichever break the file already used, so saving does not rewrite every
    // line ending of a crlf file.
    std::string m_line_break{"\n"};
    // a file with both kinds of break: every line keeps its own CR at its end (hidden when drawn),
    // and the lines are joined with LF only, so a save writes each break as it was read.
    bool m_mixed_breaks{};
    std::string m_search{};
    s64 m_search_hit{-1};   // line of the current match, -1 for none
    s64 m_search_total{};   // lines that hold the words
    s64 m_search_pos{};     // place of the current match among them
    s64 m_line_index{};
    bool m_editable{};
    bool m_text_dirty{};

    // Range selection state
    s64 m_range_anchor{0};
    s64 m_range_start{0};
    s64 m_range_end{0};
    s64 m_adjust_orig_start{0};
    s64 m_adjust_orig_end{0};
    bool m_selecting_range{false};
    bool m_has_range{false};
    bool m_adjusting_range{false};

    // Streamed large file pager state
    s64 m_current_page{0};
    s64 m_viewport_rows{17};
    s64 m_buffer_rows{34};
    float m_font_size{18.f};
    bool m_zl_modifier_used{false};
    double m_step_wait_ms{}; // towards the next line of a held direction, 60 a second
    bool m_touch_was_pinch{false};
    bool m_held_down_at_bottom{false};
    bool m_held_up_at_top{false};
    bool m_pending_remote_edit{false};
    std::vector<s64> m_page_offsets{0};
    std::vector<s64> m_page_start_lines{1};
    s64 m_stream_start_line{1};
    std::map<s64, text_helper::Page> m_page_cache{};

    bool m_is_image_file{};
    std::function<bool(const fs::FsPath&)> m_image_pick{};
    int m_image{};
    int m_image_w{};
    int m_image_h{};
    s64 m_rotation{0};
    gfx::ImageViewport m_viewport{};
    bool m_fullscreen{};

    s64 m_start{};
    s64 m_index{}; // where i am in the array
};

} // namespace sphaira::ui::menu::fileview
