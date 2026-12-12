
// RowButton.h - list-row button used by Member 3 screens (exercise rows and tree rows).
// It is an ordinary owner-drawn button; main.cpp's drawButton hands BTN_ROW to paintRowButton().
// Label format: "left text\tright text". Extra state lives in window properties (see setRow).
#pragma once

#include <windows.h>
#include <string>
#include "../../member1/gui/Widgets.h"

namespace ft {
namespace ui {

const int BTN_ROW = 7;  // Member 1 uses 1..6

enum RowFlag {
    ROW_DONE = 1,
    ROW_HIT = 2,
    ROW_EXPANDABLE = 4,
    ROW_EXPANDED = 8,
    ROW_TREE = 16,
    ROW_DIM = 32
};

inline void setRow(HWND h, const std::string& text, int depth, int flags) {
    SetPropA(h, "rowflags", (HANDLE)(INT_PTR)flags);
    SetPropA(h, "rowdepth", (HANDLE)(INT_PTR)depth);
    SetWindowTextA(h, text.c_str());
    InvalidateRect(h, nullptr, FALSE);
}

inline void paintRowButton(
    HDC dc,
    HWND hw,
    const RECT& r,
    bool pressed,
    const std::string& label,
    HFONT bold,
    HFONT normal,
    HFONT smallFont
) {
    int flags = (int)(INT_PTR)GetPropA(hw, "rowflags");
    int depth = (int)(INT_PTR)GetPropA(hw, "rowdepth");

    bool sel = isSelected(hw);

    size_t tab = label.find('\t');
    std::string left = label.substr(0, tab);
    std::string right = (tab == std::string::npos)
        ? ""
        : label.substr(tab + 1);

    int cy = (r.top + r.bottom) / 2;

    bool done = (flags & ROW_DONE) != 0;

    COLORREF textColor =
        (flags & ROW_DIM) || (done && !(flags & ROW_TREE))
        ? theme::MUTED
        : theme::TEXT;

    (void)normal;

    // TREE ROW
    if (flags & ROW_TREE) {

        if (sel)
            fillRound(dc, r, 14, theme::PALE, theme::LIME_DARK, 2);
        else if (flags & ROW_HIT)
            fillRound(dc, r, 14, theme::LIME, theme::LIME_DARK, 1);
        else if (pressed)
            fillRound(dc, r, 14, theme::PALE, theme::PALE);

        int x = r.left + 10 + depth * 22;

        // Expand / collapse button
        if (flags & ROW_EXPANDABLE) {
            RECT b = { x, cy - 7, x + 14, cy + 7 };

            fillRound(dc, b, 4, theme::WHITE, theme::LIME_DARK);

            HPEN pen = CreatePen(PS_SOLID, 2, theme::LIME_DARK);
            HGDIOBJ old = SelectObject(dc, pen);

            MoveToEx(dc, x + 3, cy, nullptr);
            LineTo(dc, x + 11, cy);

            if (!(flags & ROW_EXPANDED)) {
                MoveToEx(dc, x + 7, cy - 4, nullptr);
                LineTo(dc, x + 7, cy + 4);
            }

            SelectObject(dc, old);
            DeleteObject(pen);

        } else {
            circle(dc, x + 7, cy, 2, theme::MUTED, theme::MUTED);
        }

        x += 24;

        // Completed indicator
        if (done) {
            circle(dc, x + 8, cy, 8,
                   theme::LIME_DARK, theme::LIME_DARK);

            tick(dc, x + 8, cy, theme::WHITE);
            x += 22;
        }

        RECT t = {
            x,
            r.top,
            r.right - 150,
            r.bottom
        };

        drawText(
            dc,
            left,
            t,
            depth <= 2 ? bold : smallFont,
            textColor,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
        );

        RECT d = {
            r.right - 146,
            r.top,
            r.right - 10,
            r.bottom
        };

        drawText(
            dc,
            right,
            d,
            smallFont,
            theme::MUTED,
            DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
        );

        return;
    }

    // CARD-STYLE ROW (planner exercise list)

    fillRound(
        dc,
        r,
        22,
        sel ? theme::PALE : (pressed ? theme::PALE : theme::WHITE),
        sel ? theme::LIME_DARK : theme::BORDER,
        sel ? 2 : 1
    );

    if (done) {
        circle(dc, r.left + 26, cy, 12,
               theme::LIME_DARK, theme::LIME_DARK);

        tick(dc, r.left + 26, cy, theme::WHITE);

    } else {
        circle(dc, r.left + 26, cy, 12,
               theme::WHITE, theme::BORDER, 2);
    }

    RECT t = {
        r.left + 52,
        r.top,
        r.right - 150,
        r.bottom
    };

    drawText(
        dc,
        left,
        t,
        bold,
        textColor,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
    );

    RECT d = {
        r.right - 146,
        r.top,
        r.right - 16,
        r.bottom
    };

    drawText(
        dc,
        right,
        d,
        smallFont,
        theme::MUTED,
        DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
    );
}

}  // namespace ui
}  // namespace ft
