#if ENABLE_NETWORK_INSTALL

#include "ui/menus/dbi/dbi_internal.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "i18n.hpp"
#include "ui/nvg_onyx.hpp"
#include "ui/nvg_util.hpp"
#include "utils/utils.hpp"

#include <algorithm>
#include <cstdio>
#include <vector>

namespace sphaira::ui::menu::dbi {

namespace {

// under the graph and the summary: the glass card of the lists in the Onyx theme
void DrawPanel(NVGcontext* vg, const Theme* theme, const Vec4& v) {
    gfx::drawRect(vg, v, theme->GetColour(theme->onyx ? ThemeEntryID_GRID : ThemeEntryID_PROGRESSBAR_BACKGROUND), gfx::cardRadius(theme, 3.f));
}

} // namespace

void InstallSession::DrawInstalling(NVGcontext* vg, Theme* theme) {
    const auto state = m_state.load();
    // the package being written: its planned size (0 = not known, e.g. a stream) and the bytes written so far.
    s64 pkg_size{};
    bool pkg_sd = false;
    if (m_current_package < m_queue.size()) {
        const auto& entry = m_queue[m_current_package];
        if (entry.install_selected && !entry.installed
            && R_SUCCEEDED(entry.analysis_result) && (!entry.install_result.has_value() || R_SUCCEEDED(*entry.install_result))) {
            pkg_size = std::max<s64>(0, PlanSize(entry));
            pkg_sd = entry.install_sd;
        }
    }
    s64 pkg_written = std::max<s64>(0, m_total_write.load() - m_package_write_start);
    if (pkg_size > 0) {
        pkg_written = std::min(pkg_written, pkg_size);
    }
    // yellow bar in the header = remaining bytes of the package being written, on its dest only.
    if (state == State::Installing && pkg_size > 0) {
        if (pkg_sd) {
            SetStorageInstallProgress(0, 0, pkg_written, pkg_size);
        } else {
            SetStorageInstallProgress(pkg_written, pkg_size, 0, 0);
        }
    } else {
        ClearStorageHighlight();
    }

    // once the queue has ended the live header, progress bar and graph have
    // nothing left to say, so that space goes to the session summary instead.
    if (state == State::Summary || state == State::Cancelled || state == State::Failed) {
        DrawSummaryPanel(vg, theme, Vec4{70.f, GetY() + 8.f, 1140.f, 214.f});
        DrawBottomList(vg, theme);
        return;
    }

    // Header speed and ETA use the average write rate over the whole graph
    // history window (~48 s, near a minute), not the instantaneous rate. The
    // moment-to-moment R/W speeds are shown per line on the graph below, so the
    // header stays a single stable "how fast is this going overall" number.
    const s64 avg_write_bps = AvgWriteBps();
    const double speed_mib = static_cast<double>(avg_write_bps) / (1024.0 * 1024.0);

    // the same number as the screensaver and the mini badge (OverallRatio): by bytes, estimates included
    const s64 overall_done = OverallDone();
    const auto overall = OverallRatio();
    const bool has_deferred_plan = !overall;
    const double overall_ratio = overall.value_or(0.0);

    const auto format_eta = [&](s64 bytes_left) -> std::string {
        // under four samples the rate is still settling and the figure jumps
        // around by minutes between frames.
        return m_history_count < 4 ? std::string{} : FormatEta(bytes_left, avg_write_bps);
    };
    const auto pkg_eta = pkg_size > pkg_written ? format_eta(pkg_size - pkg_written) : std::string{};
    const auto total_eta = (!has_deferred_plan && m_plan_total_bytes > overall_done)
        ? format_eta(m_plan_total_bytes - overall_done) : std::string{};

    char avg_buf[32]{};
    std::snprintf(avg_buf, sizeof(avg_buf), "%.2f MiB/s", speed_mib);
    char overall_buf[16]{};
    if (has_deferred_plan) {
        std::snprintf(overall_buf, sizeof(overall_buf), "--");
    } else {
        std::snprintf(overall_buf, sizeof(overall_buf), "%.0f%%", overall_ratio * 100.0);
    }
    // three rows: the queue as a whole; speed and time left; the current game with its own numbers.
    constexpr float ROW_FONT = 17.f;
    // the Onyx texts are larger: the rows and the bars stand further apart, the graph is lower
    const float row_y[]{theme->onyx ? 1.f : 4.f, 25.f, theme->onyx ? 49.f : 46.f};
    const float bar_y[]{theme->onyx ? 74.f : 68.f, theme->onyx ? 92.f : 83.f};
    const float plot_y = theme->onyx ? 110.f : 98.f;
    const auto info_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
    const auto selected_col = theme->GetColour(ThemeEntryID_TEXT_SELECTED);
    const auto failed_col = m_stats.failed ? std::optional{theme->GetColour(ThemeEntryID_ERROR)} : std::nullopt;
    const bool known_batch = HasKnownBatchTotals(m_origin);
    std::vector<StatItem> row1;
    if (known_batch) {
        const auto pos = SelectedQueuePosition(m_queue, m_current_package);
        row1 = {
            {"Package"_i18n, std::to_string(pos.number) + "/" + std::to_string(pos.count)},
            {"Overall"_i18n, overall_buf, selected_col},
        };
    } else {
        row1 = {{"Mode"_i18n, m_origin == TransportOrigin::Mtp ? "MTP" : "FTP"}};
    }
    row1.push_back({"Installed"_i18n, std::to_string(m_stats.installed)});
    row1.push_back({"Failed"_i18n, std::to_string(m_stats.failed), failed_col});
    DrawStatRow(vg, info_col, 70.f, GetY() + row_y[0], ROW_FONT, row1);

    std::vector<StatItem> row2{{"Average speed"_i18n, avg_buf, selected_col}};
    if (!pkg_eta.empty() || !total_eta.empty()) {
        // "this game / the whole queue"; a stream does not know the queue, so only the game.
        auto remaining = pkg_eta.empty() ? std::string{"--"} : pkg_eta;
        if (known_batch) {
            remaining += " / " + (total_eta.empty() ? std::string{"--"} : total_eta);
        }
        row2.push_back({"Remaining"_i18n, std::move(remaining)});
    }
    DrawStatRow(vg, info_col, 70.f, GetY() + row_y[1], ROW_FONT, row2);

    const auto display_title = !m_current_title.empty()
        ? m_current_title
        : (m_current_package < m_queue.size() ? m_queue[m_current_package].file_name : "");
    if (!display_title.empty()) {
        // the numbers sit in a fixed block at the right edge, each value in a fixed slot after its label,
        // so the labels never move while the values grow; the title takes what is left and scrolls when longer.
        const float y = GetY() + row_y[2];
        constexpr float RIGHT = 70.f + 1140.f;
        constexpr float LABEL_GAP = 6.f;
        constexpr float CELL_GAP = 24.f;
        gfx::fontSize(vg, ROW_FONT);
        float b[4];
        const auto text_w = [&](const std::string& s) {
            gfx::textBounds(vg, 0, 0, b, s.c_str());
            return b[2] - b[0];
        };
        // "Written: 500 MB / 15 GB": what is on the drive of the package's size, one cell.
        const float value_w = text_w("000.00 WW / 000.00 WW");
        const std::pair<std::string, std::string> cells[] = {
            {"Written"_i18n + ":", utils::formatSizeStorage(pkg_written) + " / "
                + (pkg_size > 0 ? utils::formatSizeStorage(pkg_size) : std::string{"--"})},
        };
        float block_w = CELL_GAP * (std::size(cells) - 1);
        for (const auto& [label, value] : cells) {
            block_w += text_w(label) + 0.7f + LABEL_GAP + value_w;
        }
        float x = RIGHT - block_w;
        const float title_w = std::max(0.f, x - CELL_GAP - 70.f);
        m_scroll_install_title.Draw(vg, true, 70.f, y, title_w, ROW_FONT, NVG_ALIGN_LEFT | NVG_ALIGN_TOP,
            theme->GetColour(ThemeEntryID_TEXT), display_title);
        for (const auto& [label, value] : cells) {
            gfx::drawTextArgs(vg, x, y, ROW_FONT, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info_col, "%s", label.c_str());
            gfx::drawTextArgs(vg, x + 0.7f, y, ROW_FONT, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info_col, "%s", label.c_str());
            x += text_w(label) + 0.7f + LABEL_GAP;
            gfx::drawTextArgs(vg, x, y, ROW_FONT, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, theme->GetColour(ThemeEntryID_TEXT), "%s", value.c_str());
            x += value_w + CELL_GAP;
        }
    }
    // two bars of the same size, a percentage beside each: the current game on top, the whole queue underneath.
    {
        constexpr float BAR_W = 1090.f; // the rest of the 1140 px row is for the percentage
        const auto pct_col = theme->GetColour(ThemeEntryID_TEXT);
        const auto draw_bar = [&](float y, double ratio, bool known) {
            const Vec4 bar{70.f, y, BAR_W, 10.f};
            gfx::drawRect(vg, bar, theme->GetColour(ThemeEntryID_PROGRESSBAR_BACKGROUND), 3.f);
            if (known && ratio > 0.0) {
                gfx::drawRect(vg, bar.x, bar.y, bar.w * static_cast<float>(ratio), bar.h, theme->GetColour(ThemeEntryID_PROGRESSBAR), 3.f);
            }
            if (known) {
                gfx::drawTextArgs(vg, bar.x + bar.w + 12.f, bar.y + bar.h / 2.f, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, pct_col, "%.0f%%", ratio * 100.0);
            } else {
                gfx::drawTextArgs(vg, bar.x + bar.w + 12.f, bar.y + bar.h / 2.f, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE, pct_col, "--");
            }
        };
        // the top bar is the game in the row above (its numbers); a stream without a planned size
        // falls back to the transfer it reports.
        const bool current_known = pkg_size > 0 || m_progress_size > 0;
        const double current_ratio = pkg_size > 0
            ? std::clamp<double>((double)pkg_written / (double)pkg_size, 0.0, 1.0)
            : current_known ? std::clamp<double>((double)m_progress_offset / (double)m_progress_size, 0.0, 1.0) : 0.0;
        // the whole queue by bytes; a stream (MTP/FTP) does not say how many packages come, so its overall is unknown
        draw_bar(GetY() + bar_y[0], current_ratio, current_known);
        draw_bar(GetY() + bar_y[1], overall_ratio, overall.has_value());
    }

    // R/W speed graph: red = source read, blue = storage write.
    {
        const auto red = nvgRGBA(231, 76, 60, 255);
        const auto blue = nvgRGBA(52, 152, 219, 255);
        const Vec4 plot{110.f, GetY() + plot_y, 930.f, 220.f - plot_y};
        const float pad = 4.f;

        DrawPanel(vg, theme, plot);

        // labels to the left of the plot.
        gfx::drawTextArgs(vg, plot.x - 14.f, plot.y + plot.h * 0.30f, 20.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, red, "R");
        gfx::drawTextArgs(vg, plot.x - 14.f, plot.y + plot.h * 0.70f, 20.f, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE, blue, "W");

        // readout is averaged over the last few samples so a single idle window
        // (read waiting on decompress/write) does not make it flicker to 0.
        const auto avg_mib = [&](const std::array<s64, SPEED_HISTORY>& history) -> double {
            const size_t n = std::min<size_t>(m_history_count, 4);
            if (!n) return 0.0;
            s64 sum = 0;
            for (size_t i = 0; i < n; i++) {
                const auto idx = (m_history_index + SPEED_HISTORY - 1 - i) % SPEED_HISTORY;
                sum += history[idx];
            }
            return (double)sum / (double)n / (1024.0 * 1024.0);
        };
        // captioned "now" so it reads as the momentary rate, distinct from the
        // averaged figure in the header line above.
        gfx::drawTextArgs(vg, plot.x + plot.w + 14.f, plot.y + 2.f, 13.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP,
            theme->GetColour(ThemeEntryID_TEXT_INFO), "%s", "Now"_i18n.c_str());
        const auto draw_readout = [&](float ry, NVGcolor colour, double mib) {
            char buf[32]{};
            std::snprintf(buf, sizeof(buf), "%.1f MiB/s", mib);
            gfx::drawTextBold(vg, plot.x + plot.w + 14.f, ry, 18.f, colour, buf, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        };
        draw_readout(plot.y + plot.h * 0.30f, red, avg_mib(m_read_history));
        draw_readout(plot.y + plot.h * 0.70f, blue, avg_mib(m_write_history));

        if (m_history_count >= 2) {
            s64 peak = 1;
            for (size_t i = 0; i < m_history_count; i++) {
                const auto idx = (m_history_index + SPEED_HISTORY - m_history_count + i) % SPEED_HISTORY;
                peak = std::max({peak, m_read_history[idx], m_write_history[idx]});
            }
            const double peak_mib = (double)peak / (1024.0 * 1024.0);

            // round the gridline step to a "nice" 1/2/5 x 10^n MiB/s, then pick
            // the top of scale as a whole number of steps that clears the peak.
            // A 1 MiB/s floor keeps slow transfers from filling the whole plot.
            const auto nice_step = [](double range) -> double {
                double s = 1.0;
                while (true) {
                    if (range <= s) return s;
                    if (range <= s * 2.0) return s * 2.0;
                    if (range <= s * 5.0) return s * 5.0;
                    s *= 10.0;
                }
            };
            const double step_mib = nice_step(std::max(peak_mib, 1.0) / 4.0);
            int steps = 1;
            while (step_mib * steps < peak_mib) steps++;
            const double top_mib = step_mib * steps;
            const double top = top_mib * 1024.0 * 1024.0;

            // clip lines and grid to the plot so nothing bleeds past its edges.
            nvgSave(vg);
            nvgIntersectScissor(vg, plot.x, plot.y, plot.w, plot.h);

            auto grid_col = theme->GetColour(ThemeEntryID_TEXT);
            grid_col.a = 0.12f;
            const auto label_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
            const float inner_h = plot.h - pad * 2.f;
            for (int k = 0; k <= steps; k++) {
                const float gy = plot.y + plot.h - pad - inner_h * (float)k / (float)steps;
                nvgBeginPath(vg);
                nvgMoveTo(vg, plot.x + pad, gy);
                nvgLineTo(vg, plot.x + plot.w - pad, gy);
                nvgStrokeColor(vg, grid_col);
                nvgStrokeWidth(vg, 1.f);
                nvgStroke(vg);
                if (k > 0) {
                    const double val = step_mib * k;
                    if (k == steps) {
                        gfx::drawTextArgs(vg, plot.x + pad + 4.f, gy + 2.f, 12.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, label_col, "%g MiB/s", val);
                    } else {
                        gfx::drawTextArgs(vg, plot.x + pad + 4.f, gy + 2.f, 12.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, label_col, "%g", val);
                    }
                }
            }

            const auto draw_line = [&](const std::array<s64, SPEED_HISTORY>& history, NVGcolor colour) {
                nvgBeginPath(vg);
                for (size_t i = 0; i < m_history_count; i++) {
                    const auto idx = (m_history_index + SPEED_HISTORY - m_history_count + i) % SPEED_HISTORY;
                    // newest sample is pinned to the right edge.
                    const auto slot = SPEED_HISTORY - m_history_count + i;
                    const float x = plot.x + pad + (plot.w - pad * 2.f) * slot / (SPEED_HISTORY - 1);
                    const double frac = std::clamp((double)history[idx] / top, 0.0, 1.0);
                    const float y = plot.y + plot.h - pad - inner_h * (float)frac;
                    if (i == 0) nvgMoveTo(vg, x, y);
                    else nvgLineTo(vg, x, y);
                }
                nvgStrokeColor(vg, colour);
                nvgStrokeWidth(vg, 2.f);
                nvgStroke(vg);
            };
            // additive blend so where the red (R) and blue (W) lines overlap
            // they sum into a bright mixed colour, making crossings obvious
            // instead of one line simply hiding the other. Restored with the
            // enclosing nvgRestore (composite op is part of the saved state).
            nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
            draw_line(m_read_history, red);
            draw_line(m_write_history, blue);

            nvgRestore(vg);
        }
    }

    DrawBottomList(vg, theme);
}

void InstallSession::DrawBottomList(NVGcontext* vg, Theme* theme) {
    // caller holds m_mutex.
    if (m_show_errors) {
        const auto error_col = theme->GetColour(ThemeEntryID_ERROR);
        const auto info_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
        m_error_list->Draw(vg, theme, m_errors.size(), m_error_index, [this, error_col, info_col](NVGcontext* vg, Theme* theme, Vec4 v, s64 index) {
            const auto& error = m_errors[index];
            if (index == m_error_index) {
                gfx::drawRectOutline(vg, theme, 2.f, v);
            }
            gfx::drawTextArgs(vg, v.x + 10.f, v.y + 7.5f, 16.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, error_col,
                "%ld. %s — %s", index + 1, error.stage.c_str(), error.name.c_str());

            // second line: the raw code, its symbolic name, and the plain
            // language explanation when sphaira has one for it.
            auto text = ResultText(error.rc);
            if (!error.code_name.empty()) {
                text += "  " + error.code_name;
            }
            if (!error.detail.empty()) {
                text += "  —  " + error.detail;
            }
            gfx::drawTextArgs(vg, v.x + 26.f, v.y + 30.5f, 14.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, info_col, "%s", text.c_str());
        });
        return;
    }

    m_log_list->Draw(vg, theme, m_log.size(), List::NO_FOCUS, [this](NVGcontext* vg, Theme* theme, Vec4 v, s64 index) {
        const auto& entry = m_log[index];
        NVGcolor colour;
        switch (entry.kind) {
            case LogKind::Success: colour = nvgRGB(80, 200, 120); break;
            case LogKind::Warning: colour = nvgRGB(230, 170, 50); break;
            case LogKind::Error:   colour = theme->GetColour(ThemeEntryID_ERROR); break;
            default:               colour = theme->GetColour(ThemeEntryID_TEXT); break;
        }
        gfx::drawTextArgs(vg, v.x + 4.f, v.y + 5.f, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, colour, "%s", entry.text.c_str());
        // no bold font face is loaded, so fake bold for events by over-drawing
        // with a sub-pixel x offset to thicken the strokes.
        if (entry.kind == LogKind::Event) {
            gfx::drawTextArgs(vg, v.x + 4.7f, v.y + 5.f, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, colour, "%s", entry.text.c_str());
        }
    });
}

void InstallSession::DrawSummaryPanel(NVGcontext* vg, Theme* theme, const Vec4& area) {
    // caller holds m_mutex.
    DrawPanel(vg, theme, area);

    const auto info_col = theme->GetColour(ThemeEntryID_TEXT_INFO);
    const auto text_col = theme->GetColour(ThemeEntryID_TEXT);
    const auto error_col = theme->GetColour(ThemeEntryID_ERROR);
    const auto good_col = nvgRGB(80, 200, 120);
    const auto warn_col = nvgRGB(230, 170, 50);

    const float x = area.x + 20.f;
    float y = area.y + 10.f;

    // headline: what the run ended as.
    const auto outcome = m_state == State::Cancelled ? "Session cancelled"_i18n
        : m_session_failed ? "Session failed"_i18n
        : !m_errors.empty() ? "There were errors during the session"_i18n : "Queue finished"_i18n;
    const auto outcome_col = m_state == State::Cancelled ? warn_col
        : m_session_failed ? error_col : !m_errors.empty() ? warn_col : good_col;
    gfx::drawTextArgs(vg, x, y, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, text_col, "%s", "Session summary"_i18n.c_str());
    gfx::drawTextArgs(vg, x + 0.7f, y, 20.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, text_col, "%s", "Session summary"_i18n.c_str());
    gfx::drawTextArgs(vg, area.x + area.w - 20.f, y, 20.f, NVG_ALIGN_RIGHT | NVG_ALIGN_TOP, outcome_col, "%s", outcome.c_str());
    y += 32.f;

    const auto seconds = m_stats.elapsed_ns / 1000000000ULL;
    const double avg_mib = seconds
        ? (double)m_stats.write_bytes / (double)seconds / (1024.0 * 1024.0) : 0.0;
    const double peak_mib = (double)m_peak_write_bps.load() / (1024.0 * 1024.0);
    const auto fmt_speed = [](double mib) {
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%.2f MiB/s", mib);
        return std::string{buf};
    };

    DrawStatRow(vg, info_col, x, y, 17.f, {
        {"Installed"_i18n, std::to_string(m_stats.installed), m_stats.installed ? std::optional{good_col} : std::nullopt},
        {"Skipped"_i18n, std::to_string(m_stats.skipped)},
        {"Failed"_i18n, std::to_string(m_stats.failed), m_stats.failed ? std::optional{error_col} : std::nullopt},
        {"Packages"_i18n, std::to_string(m_queue.size())},
    });
    y += 28.f;

    DrawStatRow(vg, info_col, x, y, 17.f, {
        {"Duration"_i18n, FormatDuration(m_stats.elapsed_ns)},
        {"Average speed"_i18n, fmt_speed(avg_mib)},
        {"Peak speed"_i18n, fmt_speed(peak_mib)},
    });
    y += 28.f;

    // read is what came off the source (compressed, over usb); written is what
    // actually landed in storage after decompression, so the two differ for nsz.
    DrawStatRow(vg, info_col, x, y, 17.f, {
        {"Received"_i18n, utils::formatSizeStorage(std::max<s64>(0, m_stats.read_bytes))},
        {"Written"_i18n, utils::formatSizeStorage(std::max<s64>(0, m_stats.write_bytes))},
    });
    y += 28.f;

    DrawStatRow(vg, info_col, x, y, 17.f, {
        {"microSD"_i18n, utils::formatSizeStorage(std::max<s64>(0, m_stats.sd_bytes))},
        {"System memory"_i18n, utils::formatSizeStorage(std::max<s64>(0, m_stats.nand_bytes))},
    });
    y += 30.f;

    if (!m_errors.empty()) {
        gfx::drawTextArgs(vg, x, y, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, error_col, "%s — %s",
            (std::to_string(m_errors.size()) + " " + "error(s) recorded"_i18n).c_str(),
            "press Y to review them, they are also saved to errors.txt"_i18n.c_str());
    } else {
        gfx::drawTextArgs(vg, x, y, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, good_col, "%s",
            "No errors recorded."_i18n.c_str());
    }

    if (!m_compat_warnings.empty()) {
        y += 24.f;
        gfx::drawTextArgs(vg, x, y, 15.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP, warn_col, "%s (%zu)",
            "Compatibility warning: firmware update required to launch"_i18n.c_str(),
            m_compat_warnings.size());
    }
}

} // namespace sphaira::ui::menu::dbi

#endif
