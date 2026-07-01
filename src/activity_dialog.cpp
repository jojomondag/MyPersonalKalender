#include "activity_dialog.h"
#include "theme.h"
#include <cstring>
#include <algorithm>

void ActivityDialog::openNew(int dayMin, int dayMax, int startMins, int endMins) {
    m_isNew = true;
    m_accepted = false;
    m_done = false;
    m_id.clear();
    memset(m_title, 0, sizeof(m_title));
    memset(m_days, 0, sizeof(m_days));
    for (int d = dayMin; d <= dayMax; ++d)
        m_days[d] = true;
    m_dayOfWeek = dayMin;
    m_startHour = startMins / 60;
    m_startMin = startMins % 60;
    m_endHour = endMins / 60;
    m_endMin = endMins % 60;
    m_color[0] = 0.914f; m_color[1] = 0.271f; m_color[2] = 0.376f;
    m_recurring = false;
    m_wantOpen = true;
}

void ActivityDialog::openEdit(const Activity& act) {
    m_isNew = false;
    m_accepted = false;
    m_done = false;
    m_id = act.id;
    memset(m_title, 0, sizeof(m_title));
    strncpy(m_title, act.title.c_str(), sizeof(m_title) - 1);
    m_dayOfWeek = act.dayOfWeek;
    m_startHour = act.startMins / 60;
    m_startMin = act.startMins % 60;
    m_endHour = act.endMins / 60;
    m_endMin = act.endMins % 60;
    ImVec4 c = ImGui::ColorConvertU32ToFloat4(act.color);
    m_color[0] = c.x; m_color[1] = c.y; m_color[2] = c.z;
    m_recurring = act.recurring;
    m_wantOpen = true;
}

void ActivityDialog::render() {
    if (m_wantOpen) {
        ImGui::OpenPopup("Activity##dlg");
        m_wantOpen = false;
    }

    float S = Theme::dpiScale;

    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImGui::ColorConvertU32ToFloat4(Theme::Background));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(Theme::Text));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::ColorConvertU32ToFloat4(Theme::Secondary));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(Theme::Accent));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(IM_COL32(0xc7,0x3e,0x54,0xFF)));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f * S);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f * S);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f * S, 12.0f * S));

    ImGui::SetNextWindowSize(ImVec2(420 * S, 0), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("Activity##dlg", nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {

        ImGui::PushFont(Fonts::normal_);

        ImGui::Text(m_isNew ? "Add Activity" : "Edit Activity");
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##title", "Activity name...", m_title, sizeof(m_title));
        ImGui::Spacing();

        if (m_isNew) {
            // Multi-day checkboxes for new activities
            static const char* shortDays[] = {"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
            ImGui::Text("Days");
            for (int i = 0; i < 7; ++i) {
                if (i > 0) ImGui::SameLine();
                ImGui::Checkbox(shortDays[i], &m_days[i]);
            }
        } else {
            // Single-day dropdown for editing
            const char* days[] = {"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
            ImGui::SetNextItemWidth(-1);
            ImGui::Combo("##day", &m_dayOfWeek, days, 7);
        }
        ImGui::Spacing();

        ImGui::Text("Start Time");
        ImGui::SetNextItemWidth(100 * S);
        ImGui::DragInt("##sh", &m_startHour, 0.3f, 0, 23, "%02d h");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100 * S);
        ImGui::DragInt("##sm", &m_startMin, 1.0f, 0, 59, "%02d m");
        m_startHour = std::clamp(m_startHour, 0, 23);
        m_startMin = std::clamp(m_startMin, 0, 59);

        ImGui::Text("End Time");
        ImGui::SetNextItemWidth(100 * S);
        ImGui::DragInt("##eh", &m_endHour, 0.3f, 0, 23, "%02d h");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(100 * S);
        ImGui::DragInt("##em", &m_endMin, 1.0f, 0, 59, "%02d m");
        m_endHour = std::clamp(m_endHour, 0, 23);
        m_endMin = std::clamp(m_endMin, 0, 59);
        ImGui::Spacing();

        ImGui::ColorEdit3("Color", m_color, ImGuiColorEditFlags_NoInputs);
        ImGui::Spacing();

        ImGui::Checkbox("Repeat weekly", &m_recurring);
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("OK", ImVec2(140 * S, 0))) {
            m_accepted = true;
            m_done = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(140 * S, 0))) {
            m_done = true;
            ImGui::CloseCurrentPopup();
        }

        ImGui::PopFont();
        ImGui::EndPopup();
    }

    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(5);
}

Activity ActivityDialog::getResult() const {
    Activity a;
    a.id = m_id;
    a.title = m_title;
    if (m_isNew) {
        // Use first selected day as default
        for (int i = 0; i < 7; ++i) {
            if (m_days[i]) { a.dayOfWeek = i; break; }
        }
    } else {
        a.dayOfWeek = m_dayOfWeek;
    }
    a.startMins = m_startHour * 60 + m_startMin;
    a.endMins = m_endHour * 60 + m_endMin;
    a.color = ImGui::ColorConvertFloat4ToU32(ImVec4(m_color[0], m_color[1], m_color[2], 1.0f));
    a.recurring = m_recurring;
    return a;
}

std::vector<int> ActivityDialog::getSelectedDays() const {
    std::vector<int> result;
    for (int i = 0; i < 7; ++i) {
        if (m_days[i]) result.push_back(i);
    }
    return result;
}

void ActivityDialog::reset() {
    m_accepted = false;
    m_done = false;
    m_wantOpen = false;
}
