#include "CLedUI.h"

CLedUI::CLedUI(ui::Window* window)
    : NodeBase(window)
    , m_led(nullptr)
    , m_index(0)
{
    LoadLayout(L"CLedUI.xml");
    m_led = dynamic_cast<ui::Label*>(FindSubControl(L"led_text"));

    ui::Button* next = dynamic_cast<ui::Button*>(FindSubControl(L"led_next"));
    if (next != nullptr) {
        next->AttachClick([this](const ui::EventArgs&) {
            static const wchar_t* messages[] = {
                L"HELLO DUILIB", L"PLUGIN A ONLINE", L"COMPONENT DEMO", L"消息总线已连接"
            };
            m_index = (m_index + 1) % 4;
            if (m_led != nullptr) {
                m_led->SetText(messages[m_index]);
            }
            return true;
        });
    }
}
