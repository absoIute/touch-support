#include <Geode/cocos/platform/CCEGLViewProtocol.h>
#include "TouchEvents.h"
#include "Touch.h"

#include <cstddef>
#include <span>
#include <vector>

#include <Windows.h>
#include <winuser.h>
#include <CommCtrl.h>

//bruh
using QWORD = UINT64;

using namespace geode::prelude;

namespace
{
    constexpr UINT_PTR SUBCLASS_ID = 0x70756F74;

    HWND s_hwnd = NULL;

    void forward(HWND hwnd, std::span<const TOUCHINPUT> inputs, DWORD flag_mask, touch::Func func)
    {
        touch::Events<> events;
        std::size_t count = 0;

        for (std::size_t i = 0; i < std::min(inputs.size(), events.size()); ++i)
        {
            const auto& input = inputs[i];

            if (!(input.dwFlags & flag_mask))
                continue;

            POINT pt {
                .x = input.x / 100,
                .y = input.y / 100,
            };

            if (!ScreenToClient(hwnd, &pt))
                continue;

            events.id[count] = static_cast<int>(input.dwID);
            events.x[count] = static_cast<float>(pt.x);
            events.y[count] = static_cast<float>(pt.y);

            ++count;
        }

        if (count)
            (CCEGLView::get()->*func)(count, events.id.data(), events.x.data(), events.y.data(), inputs.front().dwTime);
    }

    void handleTouches(HWND hwnd, std::span<const TOUCHINPUT> inputs)
    {
        forward(hwnd, inputs, TOUCHEVENTF_DOWN, &CCEGLViewProtocol::handleTouchesBegin);
        forward(hwnd, inputs, TOUCHEVENTF_MOVE, &CCEGLViewProtocol::handleTouchesMove);
        forward(hwnd, inputs, TOUCHEVENTF_UP, &CCEGLViewProtocol::handleTouchesEnd);
    }
}

namespace touch
{
    LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
    {
        switch (uMsg)
        {
        case WM_TOUCH: {
            const auto count = static_cast<std::size_t>(LOWORD(wParam));
            std::vector<TOUCHINPUT> inputs(count);

            if (!GetTouchInputInfo(reinterpret_cast<HTOUCHINPUT>(lParam), static_cast<WORD>(count), inputs.data(), sizeof(TOUCHINPUT)))
                break;

            handleTouches(hwnd, inputs);
            CloseTouchInputHandle(reinterpret_cast<HTOUCHINPUT>(lParam));
            return 0;
        }

        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, &WindowProc, SUBCLASS_ID);
            if (hwnd == s_hwnd)
                s_hwnd = NULL;
            break;

        default:
            break;
        }

        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }

    UINT WINAPI GetRawInputData(HRAWINPUT hRawInput, UINT uiCommand, LPVOID pData, PUINT pcbSize, UINT cbSizeHeader)
    {
        static constexpr ULONG MI_WP_SIGNATURE = 0xFF515700; //touch/pen mouse input sig
        static constexpr ULONG SIGNATURE_MASK = 0xFFFFFF00;

        UINT ret = ::GetRawInputData(hRawInput, uiCommand, pData, pcbSize, cbSizeHeader);

        if (uiCommand != RID_INPUT || !pData || ret == static_cast<UINT>(-1) || ret < sizeof(RAWINPUTHEADER))
            return ret;

        auto ri = static_cast<RAWINPUT*>(pData);

        //if mouse input doesn't come from touch
        if (ri->header.dwType != RIM_TYPEMOUSE || (ri->data.mouse.ulExtraInformation & SIGNATURE_MASK) != MI_WP_SIGNATURE)
            return ret;

        //BYE
        ri->data.mouse.usButtonFlags = 0;
        ri->data.mouse.usButtonData = 0;
        ri->data.mouse.ulRawButtons = 0;
        ri->data.mouse.lLastX = 0;
        ri->data.mouse.lLastY = 0;

        return ret;
    }
}

void setupWindowProc()
{
    auto hwnd = WindowFromDC(wglGetCurrentDC());
    if (hwnd == NULL || hwnd == s_hwnd)
        return;

    if (!SetWindowSubclass(hwnd, &touch::WindowProc, SUBCLASS_ID, 0))
        return;

    s_hwnd = hwnd;
    RegisterTouchWindow(s_hwnd, TWF_FINETOUCH);
}

void setupHooks()
{
    (void)geode::Mod::get()->hook(reinterpret_cast<void*>(&GetRawInputData), &touch::GetRawInputData, "GetRawInputData");
}