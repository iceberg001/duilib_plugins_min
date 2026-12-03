#include "CChartUI.h"
#include <cstdlib>

CChartUI::CChartUI(ui::Window* window)
    : NodeBase(window)
{
    LoadLayout(L"CChartUI.xml");

    static const wchar_t* barNames[6] = {
        L"chart_bar_0", L"chart_bar_1", L"chart_bar_2",
        L"chart_bar_3", L"chart_bar_4", L"chart_bar_5"
    };
    for (int i = 0; i < 6; ++i) {
        m_bars[i] = dynamic_cast<ui::Control*>(FindSubControl(barNames[i]));
    }

    ui::Button* refresh = dynamic_cast<ui::Button*>(FindSubControl(L"chart_refresh"));
    if (refresh != nullptr) {
        refresh->AttachClick([this](const ui::EventArgs&) {
            UpdateBars();
            return true;
        });
    }

    UpdateBars();
}

void CChartUI::UpdateBars()
{
    for (int i = 0; i < 6; ++i) {
        if (m_bars[i] != nullptr) {
            const int height = 20 + (std::rand() % 130);
            m_bars[i]->SetAttribute(L"height", std::to_wstring(height));
        }
    }
}
