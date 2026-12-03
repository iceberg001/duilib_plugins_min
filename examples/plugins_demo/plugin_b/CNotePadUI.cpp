#include "CNotePadUI.h"
#include <windows.h>

CNotePadUI::CNotePadUI(ui::Window* window)
    : NodeBase(window)
    , m_edit(nullptr)
{
    LoadLayout(L"CNotePadUI.xml");
    m_edit = dynamic_cast<ui::RichEdit*>(FindSubControl(L"note_edit"));

    ui::Button* save = dynamic_cast<ui::Button*>(FindSubControl(L"note_save"));
    if (save != nullptr) {
        save->AttachClick([this](const ui::EventArgs&) {
            if (m_edit == nullptr) {
                return true;
            }
            DString text = m_edit->GetText();
            HANDLE file = ::CreateFileW(L"plugin_notepad.txt", GENERIC_WRITE, 0, nullptr,
                                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file != INVALID_HANDLE_VALUE) {
                DWORD written = 0;
                ::WriteFile(file, text.c_str(), static_cast<DWORD>(text.size() * sizeof(wchar_t)), &written, nullptr);
                ::CloseHandle(file);
            }
            return true;
        });
    }

    ui::Button* broadcast = dynamic_cast<ui::Button*>(FindSubControl(L"note_broadcast"));
    if (broadcast != nullptr) {
        broadcast->AttachClick([this](const ui::EventArgs&) {
            if (m_edit != nullptr) {
                DString text = m_edit->GetText();
                if (text.empty()) {
                    text = L"（空文本）";
                }
                PostNodeMessage(L"note_text", text.c_str(), static_cast<int>(text.size()), 0);
            }
            return true;
        });
    }

    ui::Button* clear = dynamic_cast<ui::Button*>(FindSubControl(L"note_clear"));
    if (clear != nullptr) {
        clear->AttachClick([this](const ui::EventArgs&) {
            if (m_edit != nullptr) {
                m_edit->SetText(L"");
            }
            return true;
        });
    }
}
