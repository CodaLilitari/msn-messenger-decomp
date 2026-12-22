#pragma once

// The 5.0 conversation history and message editor. Each message shows its writer in gray and then the
// text in the writer's own font, as the retail client does. Sizes are a local choice, because MSNP
// messages carry none.
#include "unicode_text.h"
#include "message_text.h"
#include <richedit.h>

namespace messenger {
using msn::msnp8::MessageStyle;

// The editors come with Windows. They stay loaded until the program ends.
inline bool loadEditors() { return LoadLibraryW(L"riched20.dll")!=nullptr; }

inline CHARFORMAT2W charFormat(const MessageStyle &style) {
    CHARFORMAT2W f{};
    f.cbSize=sizeof(f);
    f.dwMask=CFM_BOLD|CFM_ITALIC|CFM_UNDERLINE|CFM_STRIKEOUT|CFM_COLOR|CFM_SIZE|CFM_FACE|CFM_CHARSET;
    f.dwEffects=(style.bold ? CFE_BOLD : 0)|(style.italic ? CFE_ITALIC : 0)|
                (style.underline ? CFE_UNDERLINE : 0)|(style.strikeout ? CFE_STRIKEOUT : 0);
    f.crTextColor=style.color;
    f.yHeight=180; // Nine points
    f.bCharSet=DEFAULT_CHARSET; // Windows finds a font for letters this one lacks
    lstrcpynW(f.szFaceName,wide(style.font).c_str(),LF_FACESIZE);
    return f;
}

inline void setEditorStyle(HWND edit,const MessageStyle &style) {
    auto f=charFormat(style);
    // An empty line keeps its old font unless both are changed.
    for (WPARAM scope : {SCF_DEFAULT,SCF_ALL}) SendMessageW(edit,EM_SETCHARFORMAT,scope,reinterpret_cast<LPARAM>(&f));
}

struct Transcript {
    HWND edit;

    // A line from the program itself
    void notice(const std::string &text) const {
        MessageStyle gray;
        gray.font="Tahoma";
        gray.color=RGB(110,110,110);
        append(text+"\n",gray,0);
    }

    void message(const std::string &writer,const std::string &text,const MessageStyle &style) const {
        MessageStyle gray;
        gray.font="Tahoma";
        gray.color=RGB(110,110,110);
        append(writer+" says:\n",gray,0);
        append(text+"\n",style,150);
    }

private:
    // Whether the last line is in view. A scroll bar that is not needed yet cannot tell.
    bool atEnd() const {
        GETTEXTLENGTHEX count{GTL_NUMCHARS|GTL_PRECISE,1200};
        const auto length=SendMessageW(edit,EM_GETTEXTLENGTHEX,reinterpret_cast<WPARAM>(&count),0);
        POINTL last{};
        SendMessageW(edit,EM_POSFROMCHAR,reinterpret_cast<WPARAM>(&last),length);
        RECT area{};
        GetClientRect(edit,&area);
        return last.y<area.bottom+20;
    }

    void append(const std::string &text,const MessageStyle &style,int indent) const {
        // Someone reading older lines or copying some text is not disturbed.
        CHARRANGE kept{};
        SendMessageW(edit,EM_EXGETSEL,0,reinterpret_cast<LPARAM>(&kept));
        const bool follow=atEnd();
        POINT top{};
        SendMessageW(edit,EM_GETSCROLLPOS,0,reinterpret_cast<LPARAM>(&top));
        if (!follow) SendMessageW(edit,WM_SETREDRAW,FALSE,0);

        CHARRANGE end{0x7FFFFFFF,0x7FFFFFFF};
        SendMessageW(edit,EM_EXSETSEL,0,reinterpret_cast<LPARAM>(&end));
        PARAFORMAT2 paragraph{};
        paragraph.cbSize=sizeof(paragraph);
        paragraph.dwMask=PFM_STARTINDENT;
        paragraph.dxStartIndent=indent;
        SendMessageW(edit,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&paragraph));
        auto f=charFormat(style);
        SendMessageW(edit,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&f));
        std::wstring lines;
        for (wchar_t c : wide(text)) {
            if (c==L'\r') continue;
            lines+=c==L'\n' ? L'\r' : c;
        }
        SendMessageW(edit,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(lines.c_str()));

        if (kept.cpMin!=kept.cpMax) SendMessageW(edit,EM_EXSETSEL,0,reinterpret_cast<LPARAM>(&kept));
        if (follow) {
            SendMessageW(edit,WM_VSCROLL,SB_BOTTOM,0);
        } else {
            SendMessageW(edit,EM_SETSCROLLPOS,0,reinterpret_cast<LPARAM>(&top));
            SendMessageW(edit,WM_SETREDRAW,TRUE,0);
            RedrawWindow(edit,nullptr,nullptr,RDW_ERASE|RDW_FRAME|RDW_INVALIDATE);
        }
    }
};
} // namespace messenger
