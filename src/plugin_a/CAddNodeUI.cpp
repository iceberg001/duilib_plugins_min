#include "CAddNodeUI.h"
#include <wchar.h>
#include <cstdlib>

CAddNodeUI::CAddNodeUI(ui::Window* window)
    : CNodeBaseUI(window)
    , m_note(nullptr)
{
    LoadLayout(L"CAddNodeUI.xml");
    m_note = dynamic_cast<ui::Label*>(FindSubControl(L"add_note"));

    ui::RichEdit* editA = dynamic_cast<ui::RichEdit*>(FindSubControl(L"add_input_a"));
    ui::RichEdit* editB = dynamic_cast<ui::RichEdit*>(FindSubControl(L"add_input_b"));
    ui::Button* calc = dynamic_cast<ui::Button*>(FindSubControl(L"add_calc"));
    if (calc != nullptr) {
        calc->AttachClick([this, editA, editB](const ui::EventArgs&) {
            if (editA == nullptr || editB == nullptr) {
                return true;
            }
            const int a = _wtoi(editA->GetText().c_str());
            const int b = _wtoi(editB->GetText().c_str());
            wchar_t result[32] = { 0 };
            swprintf_s(result, 32, L"%d", a + b);
            PostNodeMessage(L"add_result", result);
            return true;
        });
    }
}

void CAddNodeUI::OnNodeMessage(const plugin_demo::NodeMessage& msg)
{
    if (wcscmp(msg.type, L"note_text") != 0 || m_note == nullptr) {
        return;
    }
    m_note->SetText(DString(L"来自插件 B 的文本：") + DString(msg.data));
}
