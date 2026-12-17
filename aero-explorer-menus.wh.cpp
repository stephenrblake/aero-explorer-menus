// ==WindhawkMod==
// @id              aero-explorer-menus
// @name            Aero Explorer Menus
// @description     Glass for desktop and File Explorer context menus, compatible with File Explorer Styler
// @version         0.5.4
// @author          Stephen Blake, based on Windows 11 File Explorer Styler by m417z
// @github          https://github.com/stephenrblake
// @homepage        https://github.com/stephenrblake/aero-explorer-menus
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lcomctl32 -ld2d1 -ldwmapi -lgdi32 -lpsapi -lole32 -loleaut32 -lruntimeobject -lshlwapi -luxtheme
// ==/WindhawkMod==

// GPL-3.0. Modified 2026-12-16 by Stephen Blake.
// Based on Windows 11 File Explorer Styler 1.7.2 by m417z.
// https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-file-explorer-styler.wh.cpp
// ==WindhawkModReadme==
/*
# Aero Explorer Menus

Styles the Windows 11 desktop and Explorer context menus and their submenus.
Explorer window backgrounds, tabs and toolbars belong to Windows 11 File Explorer
Styler. This mod does not open a XAML Diagnostics connection.

The first menu may use the Windows appearance while Windhawk resolves WinUI
symbols. Windows versions without matching symbols keep their native menus.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- disableSharedMenuGlass: false
  $name: Keep native context menus
  $description: Turn off shared glass if the command strip or menu list is misaligned.
- showMenuBorder: false
  $name: Show menu border
  $description: Draw a thin outline around desktop and Explorer menus and their submenus. The separator under the command strip stays visible either way.
- dwmBlurGlassConfig: ""
  $name: DWMBlurGlass config.ini
  $description: >-
    Enter the full path to data\config.ini to use the active DWMBlurGlass tint
    and opacity for desktop and Explorer menus, including submenus. Reopen the
    menu after editing the file. Leave blank for the built-in glass tints.
*/
// ==/WindhawkModSettings==

#undef GetCurrentTime
#include <windhawk_utils.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cwchar>
#include <string>
#include <string_view>
#include <memory>
#include <mutex>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <psapi.h>
#include <shlwapi.h>
#include <initguid.h>
#include <d2d1_1.h>
#include <dwmapi.h>
#include <windows.graphics.effects.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.Effects.h>
#include <winrt/Windows.UI.Composition.h>
#include <winrt/Windows.UI.Composition.Desktop.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.h>
using namespace winrt::Microsoft::UI::Xaml;
namespace wf = winrt::Windows::Foundation;
namespace mux = winrt::Microsoft::UI::Xaml;
namespace muxc = mux::Controls;
namespace wge = winrt::Windows::Graphics::Effects;
namespace awge = ABI::Windows::Graphics::Effects;
static std::atomic_bool unloading{};


// https://stackoverflow.com/a/51274008
template <auto fn>
struct deleter_from_fn {
    template <typename T>
    constexpr void operator()(T* arg) const {
        fn(arg);
    }
};
using string_setting_unique_ptr =
    std::unique_ptr<const WCHAR[], deleter_from_fn<Wh_FreeStringSetting>>;
// Blur background implementation, copied from TranslucentTB.
////////////////////////////////////////////////////////////////////////////////
// clang-format off
template <> inline constexpr winrt::guid winrt::impl::guid_v<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>{
    winrt::impl::guid_v<winrt::Windows::Foundation::IPropertyValue>
};

typedef enum MY_D2D1_GAUSSIANBLUR_OPTIMIZATION
{
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_SPEED = 0,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED = 1,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_QUALITY = 2,
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_FORCE_DWORD = 0xffffffff

} MY_D2D1_GAUSSIANBLUR_OPTIMIZATION;
////////////////////////////////////////////////////////////////////////////////
// windows.graphics.effects.interop.h
#ifndef BUILD_WINDOWS
namespace ABI {
#endif
namespace Windows {
namespace Graphics {
namespace Effects {

typedef interface IGraphicsEffectSource                         IGraphicsEffectSource;
typedef interface IGraphicsEffectD2D1Interop                    IGraphicsEffectD2D1Interop;


typedef enum GRAPHICS_EFFECT_PROPERTY_MAPPING
{
    GRAPHICS_EFFECT_PROPERTY_MAPPING_UNKNOWN,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORX,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORY,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORZ,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_VECTORW,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RECT_TO_VECTOR4,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_RADIANS_TO_DEGREES,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLORMATRIX_ALPHA_MODE,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR3,
    GRAPHICS_EFFECT_PROPERTY_MAPPING_COLOR_TO_VECTOR4
} GRAPHICS_EFFECT_PROPERTY_MAPPING;

//+-----------------------------------------------------------------------------
//
//  Interface:
//      IGraphicsEffectD2D1Interop
//
//  Synopsis:
//      An interface providing a Interop counterpart to IGraphicsEffect
//      and allowing for metadata queries.
//
//------------------------------------------------------------------------------

#undef INTERFACE
#define INTERFACE IGraphicsEffectD2D1Interop
DECLARE_INTERFACE_IID_(IGraphicsEffectD2D1Interop, IUnknown, "2FC57384-A068-44D7-A331-30982FCF7177")
{
    STDMETHOD(GetEffectId)(
        _Out_ GUID * id
        ) PURE;

    STDMETHOD(GetNamedPropertyMapping)(
        LPCWSTR name,
        _Out_ UINT * index,
        _Out_ GRAPHICS_EFFECT_PROPERTY_MAPPING * mapping
        ) PURE;

    STDMETHOD(GetPropertyCount)(
        _Out_ UINT * count
        ) PURE;

    STDMETHOD(GetProperty)(
        UINT index,
        _Outptr_ winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue> ** value
        ) PURE;

    STDMETHOD(GetSource)(
        UINT index,
        _Outptr_ IGraphicsEffectSource ** source
        ) PURE;

    STDMETHOD(GetSourceCount)(
        _Out_ UINT * count
        ) PURE;
};


} // namespace Effects
} // namespace Graphics
} // namespace Windows
#ifndef BUILD_WINDOWS
} // namespace ABI
#endif

template <> inline constexpr winrt::guid winrt::impl::guid_v<ABI::Windows::Graphics::Effects::IGraphicsEffectD2D1Interop>{
    0x2FC57384, 0xA068, 0x44D7, { 0xA3, 0x31, 0x30, 0x98, 0x2F, 0xCF, 0x71, 0x77 }
};

////////////////////////////////////////////////////////////////////////////////
// GaussianBlurEffect.h
struct GaussianBlurEffect : winrt::implements<GaussianBlurEffect, wge::IGraphicsEffect, wge::IGraphicsEffectSource, awge::IGraphicsEffectD2D1Interop>
{
public:
    // IGraphicsEffectD2D1Interop
    HRESULT STDMETHODCALLTYPE GetEffectId(GUID* id) noexcept override;
    HRESULT STDMETHODCALLTYPE GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept override;
    HRESULT STDMETHODCALLTYPE GetPropertyCount(UINT* count) noexcept override;
    HRESULT STDMETHODCALLTYPE GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept override;
    HRESULT STDMETHODCALLTYPE GetSourceCount(UINT* count) noexcept override;

    // IGraphicsEffect
    winrt::hstring Name();
    void Name(winrt::hstring name);

    wge::IGraphicsEffectSource Source;

    float BlurAmount = 3.0f;
    MY_D2D1_GAUSSIANBLUR_OPTIMIZATION Optimization = MY_D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED;
    D2D1_BORDER_MODE BorderMode = D2D1_BORDER_MODE_SOFT;
private:
    winrt::hstring m_name = L"GaussianBlurEffect";
};

////////////////////////////////////////////////////////////////////////////////
// GaussianBlurEffect.cpp
HRESULT GaussianBlurEffect::GetEffectId(GUID* id) noexcept
{
    if (id == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *id = CLSID_D2D1GaussianBlur;
    return S_OK;
}

HRESULT GaussianBlurEffect::GetNamedPropertyMapping(LPCWSTR name, UINT* index, awge::GRAPHICS_EFFECT_PROPERTY_MAPPING* mapping) noexcept
{
    if (index == nullptr || mapping == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    const std::wstring_view nameView(name);
    if (nameView == L"BlurAmount")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }
    else if (nameView == L"Optimization")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }
    else if (nameView == L"BorderMode")
    {
        *index = D2D1_GAUSSIANBLUR_PROP_BORDER_MODE;
        *mapping = awge::GRAPHICS_EFFECT_PROPERTY_MAPPING_DIRECT;

        return S_OK;
    }

    return E_INVALIDARG;
}

HRESULT GaussianBlurEffect::GetPropertyCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 3;
    return S_OK;
}

HRESULT GaussianBlurEffect::GetProperty(UINT index, winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>** value) noexcept try
{
    if (value == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    switch (index)
    {
        case D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION:
            *value = wf::PropertyValue::CreateSingle(BlurAmount).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION:
            *value = wf::PropertyValue::CreateUInt32((UINT32)Optimization).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        case D2D1_GAUSSIANBLUR_PROP_BORDER_MODE:
            *value = wf::PropertyValue::CreateUInt32((UINT32)BorderMode).as<winrt::impl::abi_t<winrt::Windows::Foundation::IPropertyValue>>().detach();
            break;

        default:
            return E_BOUNDS;
    }

    return S_OK;
}
catch (...)
{
    return winrt::to_hresult();
}

HRESULT GaussianBlurEffect::GetSource(UINT index, awge::IGraphicsEffectSource** source) noexcept
{
    if (source == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    if (index == 0)
    {
        winrt::copy_to_abi(Source, *reinterpret_cast<void**>(source));
        return S_OK;
    }
    else
    {
        return E_BOUNDS;
    }
}

HRESULT GaussianBlurEffect::GetSourceCount(UINT* count) noexcept
{
    if (count == nullptr) [[unlikely]]
    {
        return E_INVALIDARG;
    }

    *count = 1;
    return S_OK;
}

winrt::hstring GaussianBlurEffect::Name()
{
    return m_name;
}

void GaussianBlurEffect::Name(winrt::hstring name)
{
    m_name = name;
}

// Each flyout has its own activation state. Use the same active-window
// color for the entire menu chain, including the command strip.
static winrt::Windows::UI::Color ReadMenuTint(PCWSTR path, bool dark) {
    using Color = winrt::Windows::UI::Color;
    const Color fallback = dark ? Color{68,0,0,0} : Color{58,255,255,255};
    if (!path || !*path) return fallback;

    wchar_t value[64]{};
    const auto length = GetPrivateProfileStringW(
        L"config", dark ? L"activeBlendColorDark" : L"activeBlendColor",
        L"", value, ARRAYSIZE(value), path);
    if (!length || length > 10 || std::wcsspn(value, L"0123456789") != length)
        return fallback;

    // DWMBlurGlass stores decimal AABBGGRR, with a Windows COLORREF in the low bytes.
    const auto packed = std::wcstoull(value, nullptr, 10);
    if (packed > UINT32_MAX) return fallback;
    Color tint{static_cast<uint8_t>(packed >> 24), GetRValue(packed),
               GetGValue(packed), GetBValue(packed)};
    GetPrivateProfileStringW(L"config", L"useAccentColor", L"false",
                             value, ARRAYSIZE(value), path);
    if (!_wcsicmp(value, L"true") || !wcscmp(value, L"1")) {
        using namespace winrt::Windows::UI::ViewManagement;
        try {
            auto accent = UISettings().GetColorValue(UIColorType::Accent);
            accent.A = tint.A;
            return accent;
        } catch (...) {
            // Keep the configured color if Windows cannot supply the accent.
        }
    }
    return tint;
}

// Explorer's popup XAML island can report a different theme than its owner.
static bool ExplorerUsesDarkTheme(bool fallback = false) {
    DWORD light = 1, size = sizeof(light);
    return RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS
        ? light == 0 : fallback;
}

// One independent desktop composition target per open menu.
struct MenuGlass : std::enable_shared_from_this<MenuGlass> {
    std::wstring configPath;
    FrameworkElement::Loaded_revoker loaded;
    FrameworkElement::Unloaded_revoker unloaded;
    winrt::Windows::UI::Composition::Compositor compositor{nullptr};
    using Timer = winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer;
    winrt::weak_ref<FrameworkElement> command;
    Timer timer{nullptr};
    Timer::Tick_revoker tick;
    HWND glass{};
    RECT last{};
    HWND under{};
    bool updating{};
    bool measured{};
    bool listLogged{};
    bool optedOut{};
    void RestoreMaterial() noexcept {
        if (!optedOut) return;
        try {
            if (auto e=command.get();e && !e.IsLoaded()) {
                auto dp=submenu ? muxc::MenuFlyoutPresenter::SystemBackdropProperty()
                                : muxc::Primitives::CommandBarFlyoutCommandBar::SystemBackdropProperty();
                if (!e.ReadLocalValue(dp)) e.ClearValue(dp);
                optedOut=false;
            }
        } catch (...) {}
    }
    void PrepareMaterial(FrameworkElement const& e) {
        // Suppress only a template default, before WinUI connects the popup.
        // Never replace an app-provided material or own a backdrop target.
        if (optedOut || e.IsLoaded()) return;
        auto dp=submenu ? muxc::MenuFlyoutPresenter::SystemBackdropProperty()
                        : muxc::Primitives::CommandBarFlyoutCommandBar::SystemBackdropProperty();
        if (e.ReadLocalValue(dp)!=DependencyProperty::UnsetValue()) return;
        e.SetValue(dp,nullptr);
        optedOut=true;
        Wh_SetIntValue(submenu?L"ListOptOut":L"BarOptOut",GetCurrentProcessId());
    }
    bool submenu{};
    static constexpr auto tag = L"AeroMenus.SharedOwner";
    struct Pair {
        HWND below{};
        RECT bounds{};
        LONG join{};
        LONG emptyRow{};
    };

    // The two popup HWNDs include transparent shadow gutters. Their overlap
    // gives the sum of the two inner gutters, even for an upward-opening menu.
    winrt::weak_ref<FrameworkElement> overflow;
    static FrameworkElement FindList(FrameworkElement const& node,int depth=0) {
        if (!node || depth>9) return nullptr;
        if (auto p=node.try_as<muxc::Primitives::Popup>()) {
            if (node.Name()==L"OverflowPopup") return p.Child().try_as<FrameworkElement>();
            return nullptr;
        }
        if (node.Name()==L"PrimaryItemsRoot") return nullptr;
        using Tree=Media::VisualTreeHelper;
        for (int i=0,n=Tree::GetChildrenCount(node);i<n;i++) {
            auto child=Tree::GetChild(node,i).try_as<FrameworkElement>();
            if (auto list=FindList(child,depth+1)) return list;
        }
        return nullptr;
    }
    Pair Locate(FrameworkElement const& bar) {
        if (!bar || !bar.IsLoaded() || !bar.XamlRoot()) return {};
        double scale = bar.XamlRoot().RasterizationScale();
        LONG width = lround(bar.ActualWidth()*scale);
        LONG height = lround(bar.ActualHeight()*scale);
        if (width < 1 || height < 1) return {};
        struct Windows {
            struct Item { HWND hwnd; RECT rect; } items[16];
            int count{};
        } windows{};
        EnumThreadWindows(GetCurrentThreadId(), [](HWND w, LPARAM p)->BOOL {
            auto& list = *reinterpret_cast<Windows*>(p);
            wchar_t cls[96]{};
            RECT r{};
            if (IsWindowVisible(w) && GetClassNameW(w,cls,ARRAYSIZE(cls)) &&
                (!wcscmp(cls,L"Microsoft.UI.Content.PopupWindowSiteBridge") ||
                 !wcscmp(cls,L"Xaml_WindowedPopupClass")) &&
                GetWindowRect(w,&r) && !IsRectEmpty(&r))
                list.items[list.count++]={w,r};
            return list.count < 16;
        },reinterpret_cast<LPARAM>(&windows));
        static thread_local int lastCount=-1;
        if (lastCount!=windows.count) {
            lastCount=windows.count;
            Wh_SetIntValue(L"SharedMenuCandidates",lastCount);
        }
        Pair result{};
        // On a desktop without clipboard commands the bar can be only
        // 8 DIPs wide. The overflow popup is the only visible menu.
        bool single=submenu;
        if (!submenu && (bar.ActualWidth()<=10 ||
            bar.as<muxc::Primitives::CommandBarFlyoutCommandBar>().PrimaryCommands().Size()==0)) {
            auto list=overflow.get();
            if (!list) {
                list=FindList(bar);
                if (list) overflow=winrt::make_weak(list);
            }
            if (list && list.ActualWidth()>0 && list.ActualHeight()>0) {
                width=lround(list.ActualWidth()*scale);
                height=lround(list.ActualHeight()*scale);
                single=true;
            }
            if (!measured || (single && !listLogged)) {
                listLogged=single;
                Wh_SetIntValue(L"OverflowSize",single?width*10000+height:0);
                for (int i=0;i<std::min(4,windows.count);i++) {
                    auto r=windows.items[i].rect;
                    Wh_SetIntValue((L"PopupSize"+std::to_wstring(i)).c_str(),
                                   (r.right-r.left)*10000+r.bottom-r.top);
                }
            }
        }
        if (single) {
            // The menu list has a single popup. Only accept a unique
            // dimension match, allowing for DPI rounding of the shadow.
            LONG side=static_cast<LONG>(ceil(10*scale));
            LONG top=static_cast<LONG>(ceil(2*scale));
            LONG bottom=static_cast<LONG>(ceil(18*scale));
            for (int i=0;i<windows.count;i++) {
                auto [hwnd,r]=windows.items[i];
                if (abs(GetDpiForWindow(hwnd)-96*scale)>1) continue;
                r.left+=side; r.right-=side; r.top+=top; r.bottom-=bottom;
                if (abs(r.right-r.left-width)>2 || abs(r.bottom-r.top-height)>2) continue;
                if (result.below) return {};
                result={hwnd,r,r.top,0};
            }
            return result;
        }
        for (int i=0;i<windows.count;i++) for (int j=i+1;j<windows.count;j++) {
            const auto& a=windows.items[i];
            const auto& b=windows.items[j];
            if (abs(a.rect.left-b.rect.left)>1 || abs(a.rect.right-b.rect.right)>1 ||
                GetDpiForWindow(a.hwnd)!=GetDpiForWindow(b.hwnd)) continue;
            RECT overlap{}, bounds{};
            if (!IntersectRect(&overlap,&a.rect,&b.rect)) continue;
            LONG gutter=overlap.bottom-overlap.top;
            LONG w=a.rect.right-a.rect.left-gutter;
            LONG h1=a.rect.bottom-a.rect.top-gutter;
            LONG h2=b.rect.bottom-b.rect.top-gutter;
            if (gutter<0 || gutter>lround(40*scale) ||
                std::min({abs(h1-height),abs(h2-height),abs(h1+gutter-height),
                          abs(h2+gutter-height)})>lround(5*scale) ||
                std::min(abs(w-width),abs(w+gutter-width))>lround(5*scale) || h1<=0 || h2<=0) continue;
            if (result.below) return {};  // Never guess between multiple flyouts.
            UnionRect(&bounds,&a.rect,&b.rect);
            // WinUI medium shadow reserves 10 DIPs left/right, 2 above,
            // and 18 below. WinUI rounds each inset up independently.
            LONG side=static_cast<LONG>(ceil(10*scale));
            LONG top=static_cast<LONG>(ceil(2*scale));
            if (abs(gutter-top-static_cast<LONG>(ceil(18*scale)))>1) continue;
            bounds.left+=side;
            bounds.right-=side;
            bounds.top+=top;
            bounds.bottom-=gutter-top;
            LONG join=overlap.top+top;
            LONG emptyRow=0;
            // An empty primary popup can still reserve a full row. Only
            // trim its glass if the measured command bar identifies one
            // unambiguous window. Leave the real popup and its items alone.
            LONG tolerance=lround(5*scale);
            bool first=std::min(abs(h1-height),abs(h1+gutter-height))<=tolerance;
            bool second=std::min(abs(h2-height),abs(h2+gutter-height))<=tolerance;
            if (first!=second) {
                auto commands=bar.as<muxc::Primitives::CommandBarFlyoutCommandBar>().PrimaryCommands();
                bool visible=false;
                for (auto const& item:commands) {
                    if (item.try_as<muxc::AppBarSeparator>()) continue;
                    auto element=item.try_as<FrameworkElement>();
                    if (!element || element.Visibility()==Visibility::Visible) {
                        visible=true;
                        break;
                    }
                }
                if (!visible) {
                    emptyRow=first?h1:h2;
                    if (first==(a.rect.top<b.rect.top)) bounds.top=join;
                    else bounds.bottom=join;
                }
            }
            result={b.hwnd,bounds,join,emptyRow};
        }
        return result;
    }

    void ResetSurface() noexcept {
        RestoreLayers();
        try { if (sharedTarget) sharedTarget.Root(nullptr); } catch (...) {}
        sharedTarget=nullptr;
        HWND old=std::exchange(glass,nullptr);
        if (old && GetPropW(old,tag)==this) {
            RemovePropW(old,tag);
            DestroyWindow(old);
            if (!unloading) Wh_SetIntValue(submenu?L"IndependentListHeight":L"SharedMenuHeight",0);
        }
        under=nullptr;
    }

    void StopSharing() noexcept {
        try { if (timer) timer.Stop(); } catch (...) {}
        waitUntil=0;
        measured=false;
        listLogged=false;
        overflow={};
        tick.revoke();
        timer=nullptr;
        ResetSurface();
    }
    ~MenuGlass() { StopSharing(); RestoreMaterial(); }

    using DesktopTarget = winrt::Windows::UI::Composition::Desktop::DesktopWindowTarget;
    struct DesktopInterop : ::IUnknown {
        virtual HRESULT STDMETHODCALLTYPE CreateDesktopWindowTarget(HWND, BOOL, void**) = 0;
    };
    static DesktopTarget MakeSurface(HWND window, winrt::Windows::UI::Composition::Compositor const& compositor,
                                     winrt::Windows::UI::Color tint) {
        namespace comp = winrt::Windows::UI::Composition;
        constexpr GUID iid{0x29e691fa,0x4567,0x4dca,{0xb3,0x19,0xd0,0xf2,0x07,0xeb,0x68,0x07}};
        winrt::com_ptr<DesktopInterop> interop;
        winrt::check_hresult(compositor.as<::IUnknown>()->QueryInterface(iid,interop.put_void()));
        BOOL enabled=TRUE;
        winrt::check_hresult(DwmSetWindowAttribute(window,17,&enabled,sizeof(enabled)));
        DesktopTarget target{nullptr};
        winrt::check_hresult(interop->CreateDesktopWindowTarget(window,FALSE,winrt::put_abi(target)));
        auto blur=winrt::make_self<GaussianBlurEffect>();
        blur->Source=comp::CompositionEffectSourceParameter(L"Desktop");
        blur->BlurAmount=12.f;
        blur->BorderMode=D2D1_BORDER_MODE_HARD;
        auto effect=compositor.CreateEffectFactory(*blur).CreateBrush();
        effect.SetSourceParameter(L"Desktop",compositor.CreateHostBackdropBrush());
        auto root=compositor.CreateSpriteVisual();
        root.RelativeSizeAdjustment({1.f,1.f});
        root.Brush(effect);
        auto overlay=compositor.CreateSpriteVisual();
        overlay.RelativeSizeAdjustment({1.f,1.f});
        overlay.Brush(compositor.CreateColorBrush(tint));
        root.Children().InsertAtTop(overlay);
        target.Root(root);
        return target;
    }

    static void PaintEdge(DesktopTarget const& target, RECT bounds, LONG join, float scale, bool dark) {
        namespace comp = winrt::Windows::UI::Composition;
        auto root=target.Root().as<comp::SpriteVisual>();
        auto compositor=root.Compositor();
        auto overlay=root.Children().First().Current().as<comp::SpriteVisual>();
        float w=static_cast<float>(bounds.right-bounds.left);
        float h=static_cast<float>(bounds.bottom-bounds.top);
        using Color=winrt::Windows::UI::Color;
        overlay.Children().RemoveAll();
        const bool showBorder=Wh_GetIntSetting(L"showMenuBorder")!=0;
        if (showBorder) {
            auto outline=compositor.CreateRoundedRectangleGeometry();
            outline.Offset({0.5f,0.5f});
            outline.Size({w-1,h-1});
            float radius=8.f*scale-0.5f;
            outline.CornerRadius({radius,radius});
            auto stroke=compositor.CreateSpriteShape(outline);
            stroke.StrokeBrush(compositor.CreateColorBrush(dark ? Color{54,255,255,255} : Color{44,0,0,0}));
            stroke.StrokeThickness(1.f);
            auto frame=compositor.CreateShapeVisual();
            frame.Size({w,h});
            frame.Shapes().Append(stroke);
            overlay.Children().InsertAtTop(frame);
        }
        if (join>bounds.top && join<bounds.bottom) {
            const float inset=showBorder ? 1.f : 0.f;
            auto line=compositor.CreateSpriteVisual();
            line.Size({w-2.f*inset,1.f});
            line.Offset({inset,static_cast<float>(join-bounds.top-1),0.f});
            line.Brush(compositor.CreateColorBrush(dark ? Color{38,255,255,255} : Color{28,0,0,0}));
            overlay.Children().InsertAtTop(line);
        }
    }

    DesktopTarget sharedTarget{nullptr};
    LONG lastJoin{};

    ULONGLONG waitUntil{};
    bool WaitForFlip(RECT const& bounds);
    void SyncSurface() noexcept {
        if (updating || unloading) return;
        updating=true;
        struct Guard { bool& flag; ~Guard(){ flag=false; } } reset{updating};
        try {
            auto bar=command.get();
            if (!bar || !bar.IsLoaded()) { StopSharing(); return; }
            auto pair=Locate(bar);
            if (!measured && bar.ActualWidth()>0 && bar.ActualHeight()>0) {
                measured=true;
                Wh_SetIntValue(submenu?L"ListMeasured":L"BarMeasured",
                    int(lround(bar.ActualWidth()))*10000+int(lround(bar.ActualHeight())));
            }
            if (!pair.below) {
                if (glass) ResetSurface();
                return;
            }
            if (submenu && !glass && WaitForFlip(pair.bounds)) return;
            if (glass && GetPropW(glass,tag)!=this) ResetSurface();
            if (glass && under==pair.below && lastJoin==pair.join && EqualRect(&last,&pair.bounds) &&
                IsWindowVisible(glass)) {
                return;
            }
            if (!glass) {
                // A stock, non-activating window has no mod WndProc to outlive
                // the DLL. It stays behind the two real, interactive popups.
                constexpr DWORD ex=WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|
                    WS_EX_TRANSPARENT|WS_EX_NOREDIRECTIONBITMAP;
                glass=CreateWindowExW(ex,L"STATIC",L"",WS_POPUP,0,0,0,0,
                                      nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
                if (!glass) return;
                if (!SetPropW(glass,tag,this)) {
                    DestroyWindow(std::exchange(glass,nullptr));
                    return;
                }
                int corner=2;
                DWORD noBorder=0xfffffffe;
                BOOL dark=ExplorerUsesDarkTheme();
                DwmSetWindowAttribute(glass,20,&dark,sizeof(dark));
                DwmSetWindowAttribute(glass,33,&corner,sizeof(corner));
                DwmSetWindowAttribute(glass,34,&noBorder,sizeof(noBorder));

                if (!compositor) compositor=winrt::Windows::UI::Composition::Compositor();
                sharedTarget=MakeSurface(glass,compositor,ReadMenuTint(configPath.c_str(),dark));
            }
            auto r=pair.bounds;
            PaintEdge(sharedTarget,r,pair.join,static_cast<float>(GetDpiForWindow(pair.below))/96.f,
                      ExplorerUsesDarkTheme());
            if (!SetWindowPos(glass,pair.below,r.left,r.top,r.right-r.left,r.bottom-r.top,
                              SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOOWNERZORDER)) {
                ResetSurface();
                return;
            }
            if (layers.empty()) ClearLayers(bar);
            under=pair.below;
            last=r;
            lastJoin=pair.join;
            Wh_SetIntValue(submenu?L"ListPid53":L"BarPid53",GetCurrentProcessId());
            Wh_SetIntValue(submenu?L"IndependentListHeight":L"SharedMenuHeight",r.bottom-r.top);
            if (!submenu) Wh_SetIntValue(L"LastDrawnHeight",r.bottom-r.top);
        } catch (...) {
            Wh_SetIntValue(L"IndependentGlassError",winrt::to_hresult());
            StopSharing();
        }
    }
    void StartSharing() noexcept {
        try {
            if (unloading || timer) return;
            auto queue=winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
            if (!queue) return;
            timer=queue.CreateTimer();
            timer.Interval(std::chrono::milliseconds(16));
            tick=timer.Tick(winrt::auto_revoke,[weak=weak_from_this()](auto&&,auto&&) {
                if (auto self=weak.lock()) self->SyncSurface();
            });
            timer.Start();
            SyncSurface();
        } catch (...) { StopSharing(); }
    }
    void Attach(FrameworkElement const& e,bool list) {
        string_setting_unique_ptr path(Wh_GetStringSetting(L"dwmBlurGlassConfig"));
        if (path) configPath=path.get();
        command=winrt::make_weak(e);
        submenu=list;
        loaded=e.Loaded(winrt::auto_revoke,[weak=weak_from_this()](auto&&,auto&&) {
            if (auto self=weak.lock()) self->StartSharing();
        });
        unloaded=e.Unloaded(winrt::auto_revoke,[weak=weak_from_this()](auto&&,auto&&) {
            if (auto self=weak.lock()) self->StopSharing();
        });
        PrepareMaterial(e);
        if (e.IsLoaded()) StartSharing();
    }

    // Restore exactly the chrome we cleared if a popup closes or loses
    // its size match. Leave any subsequent theme brush changes intact.
    struct Layer {
        winrt::weak_ref<FrameworkElement> node;
        Media::Brush previous, clear;
        Thickness thickness;
    };
    std::vector<Layer> layers;
    void RestoreLayers() noexcept {
        for (auto& entry:std::exchange(layers,{})) try {
            auto node=entry.node.get();
            if (!node) continue;
            if (auto grid=node.try_as<muxc::Grid>();grid && grid.Background()==entry.clear) {
                grid.Background(entry.previous);
                grid.BorderThickness(entry.thickness);
            } else if (auto border=node.try_as<muxc::Border>();border && border.Background()==entry.clear) {
                border.Background(entry.previous);
                border.BorderThickness(entry.thickness);
            }
        } catch (...) {}
    }
    void ClearLayers(FrameworkElement const& node,int depth=0);
};
using RunFromWindowThreadProc_t = void(WINAPI*)(PVOID parameter);

bool RunFromWindowThread(HWND hWnd,
                         RunFromWindowThreadProc_t proc,
                         PVOID procParam) {
    static const UINT runFromWindowThreadRegisteredMsg =
        RegisterWindowMessage(L"Windhawk_RunFromWindowThread_" WH_MOD_ID);

    struct RUN_FROM_WINDOW_THREAD_PARAM {
        RunFromWindowThreadProc_t proc;
        PVOID procParam;
    };

    DWORD dwThreadId = GetWindowThreadProcessId(hWnd, nullptr);
    if (dwThreadId == 0) {
        return false;
    }

    if (dwThreadId == GetCurrentThreadId()) {
        proc(procParam);
        return true;
    }

    HHOOK hook = SetWindowsHookEx(
        WH_CALLWNDPROC,
        [](int nCode, WPARAM wParam, LPARAM lParam) -> LRESULT {
            if (nCode == HC_ACTION) {
                const CWPSTRUCT* cwp = (const CWPSTRUCT*)lParam;
                if (cwp->message == runFromWindowThreadRegisteredMsg) {
                    RUN_FROM_WINDOW_THREAD_PARAM* param =
                        (RUN_FROM_WINDOW_THREAD_PARAM*)cwp->lParam;
                    param->proc(param->procParam);
                }
            }

            return CallNextHookEx(nullptr, nCode, wParam, lParam);
        },
        nullptr, dwThreadId);
    if (!hook) {
        return false;
    }

    RUN_FROM_WINDOW_THREAD_PARAM param;
    param.proc = proc;
    param.procParam = procParam;
    SendMessage(hWnd, runFromWindowThreadRegisteredMsg, 0, (LPARAM)&param);

    UnhookWindowsHookEx(hook);

    return true;
}

using MenuBar = muxc::Primitives::CommandBarFlyoutCommandBar;
using MenuList = muxc::MenuFlyoutPresenter;

static thread_local std::vector<std::shared_ptr<MenuGlass>> menus;
// WinUI first measures a submenu on its preferred side. Near the monitor
// edge it can move left on a later layout pass. Do not paint a detached
// glass rectangle at the provisional location. Never move the real menu.
bool MenuGlass::WaitForFlip(RECT const& r) {
    const auto now=GetTickCount64();
    if (waitUntil && now>=waitUntil) return false;
    for (const auto& parent:menus) {
        if (parent.get()==this || parent->submenu || !parent->glass ||
            !IsWindowVisible(parent->glass)) continue;
        RECT base=parent->last;
        if (r.bottom<=base.top || r.top>=base.bottom) continue;
        MONITORINFO info{sizeof(info)};
        if (!GetMonitorInfoW(MonitorFromRect(&base,MONITOR_DEFAULTTONEAREST),&info)) continue;
        LONG width=r.right-r.left;
        if (base.right+width<=info.rcWork.right || base.left-width<info.rcWork.left) continue;
        if (r.left<base.left && r.right<=base.left+16) {
            if (waitUntil) Wh_SetIntValue(L"SubmenuFlipSettled",1);
            return false;
        }
        if (!waitUntil) {
            waitUntil=now+80;
            Wh_SetIntValue(L"SubmenuFlipSettled",0);
        }
        return true;
    }
    return false;
}
static std::mutex threadsMutex;
static std::unordered_set<DWORD> menuThreads;

// Walk just the chrome of an identified flyout. Never walk the folder tree,
// touch item templates, or follow a popup belonging to the toolbar.
void MenuGlass::ClearLayers(FrameworkElement const& node,int depth) {
    if (!node || depth>9) return;
    auto name=node.Name();
    if (node.try_as<muxc::AppBarButton>() || node.try_as<muxc::MenuFlyoutItem>()) return;
    if (auto popup=node.try_as<muxc::Primitives::Popup>()) {
        if (!submenu && name==L"OverflowPopup") {
            if (auto child=popup.Child()) ClearLayers(child.try_as<FrameworkElement>(),depth+1);
        }
        return;
    }
    if (auto grid=node.try_as<muxc::Grid>()) {
        if (name==L"ContentRoot" || name==L"PrimaryItemsRoot" ||
            name==L"OverflowContentRoot" || name==L"LayoutRoot") {
            auto clear=Media::SolidColorBrush({0,0,0,0});
            layers.push_back({winrt::make_weak(node),grid.Background(),clear,grid.BorderThickness()});
            grid.Background(clear);
            grid.BorderThickness({0,0,0,0});
        }
        if (name==L"PrimaryItemsRoot") return;
    }
    if (submenu && depth==1) {
        if (auto border=node.try_as<muxc::Border>()) {
            auto clear=Media::SolidColorBrush({0,0,0,0});
            layers.push_back({winrt::make_weak(node),border.Background(),clear,border.BorderThickness()});
            border.Background(clear);
            border.BorderThickness({0,0,0,0});
        }
        return;
    }
    using Tree=Media::VisualTreeHelper;
    for (int i=0,n=Tree::GetChildrenCount(node);i<n;i++) {
        if (auto child=Tree::GetChild(node,i).try_as<FrameworkElement>())
            ClearLayers(child,depth+1);
    }
}
static bool IsExplorerThread() {
    bool found=false;
    EnumThreadWindows(GetCurrentThreadId(),[](HWND w, LPARAM data)->BOOL {
        wchar_t cls[80]{};
        GetClassNameW(w,cls,ARRAYSIZE(cls));
        if (!_wcsicmp(cls,L"CabinetWClass") || !_wcsicmp(cls,L"XamlExplorerHostIslandWindow_WASDK")) {
            *reinterpret_cast<bool*>(data)=true;
            return FALSE;
        }
        return TRUE;
    },reinterpret_cast<LPARAM>(&found));
    return found;
}

static void ObservePresenter(void* raw) noexcept {
    static thread_local bool busy=false;
    if (!raw || busy || unloading) return;
    busy=true;
    struct Reset {bool& value; ~Reset(){value=false;}} reset{busy};
    try {
        wf::IInspectable obj{nullptr};
        winrt::copy_from_abi(obj,raw);
        // CommandBarFlyout::CreatePresenter hosts the actual command bar in
        // FlyoutPresenter.Content. MenuFlyoutPresenter is already the control.
        // Never change the wrapper or another kind of flyout content.
        if (auto wrapper=obj.try_as<muxc::FlyoutPresenter>()) {
            auto content=wrapper.Content();
            if (!content || !content.try_as<MenuBar>()) return;
            obj=content;
        }
        auto bar=obj.try_as<MenuBar>();
        auto list=obj.try_as<MenuList>();
        if ((!bar && !list) || !IsExplorerThread() ||
            Wh_GetIntSetting(L"disableSharedMenuGlass") ||
            !winrt::Windows::UI::ViewManagement::UISettings().AdvancedEffectsEnabled() ||
            winrt::Windows::UI::ViewManagement::AccessibilitySettings().HighContrast()) return;
        auto e=obj.as<FrameworkElement>();
        std::erase_if(menus,[](auto& item){return !item->command.get();});
        for (auto& item:menus) if (item->command.get()==e) {
            item->PrepareMaterial(e);
            if (e.IsLoaded()) item->StartSharing();
            return;
        }
        auto shared=std::make_shared<MenuGlass>();
        {
            std::lock_guard guard(threadsMutex);
            menuThreads.insert(GetCurrentThreadId());
        }
        shared->Attach(e,!!list);
        menus.push_back(shared);
        Wh_SetIntValue(bar?L"IndependentBarSeen":L"IndependentListSeen",GetCurrentProcessId());
    } catch (...) {
        auto hr=winrt::to_hresult();
        Wh_SetIntValue(L"MenuPresenterError",hr);
        Wh_Log(L"Leaving unsupported menu native: %08X",hr);
    }
}

// Only the documented WinRT arguments cross this boundary. The private
// DirectUI receiver is opaque and is passed straight to the original method.
using PresenterFn=HRESULT(WINAPI*)(void*,void*);
using LoadedFn=HRESULT(WINAPI*)(void*,void*,void*);
static PresenterFn prepareOriginal, childOriginal;
static LoadedFn loadedOriginal;
static HRESULT WINAPI Prepare(void* self,void* presenter) {
    HRESULT hr=prepareOriginal(self,presenter);
    if (SUCCEEDED(hr)) ObservePresenter(presenter);
    return hr;
}
static HRESULT WINAPI Child(void* self,void* child) {
    HRESULT hr=childOriginal(self,child);
    if (SUCCEEDED(hr)) ObservePresenter(child);
    return hr;
}
static HRESULT WINAPI Loaded(void* self,void* sender,void* args) {
    HRESULT hr=loadedOriginal(self,sender,args);
    if (SUCCEEDED(hr)) ObservePresenter(sender);
    return hr;
}

// WinUI 2 and 3 can both be named Microsoft.UI.Xaml.dll in Explorer.
// Resolve only the Windows App Runtime version, off the shell UI thread.
static bool InstallHooks(HMODULE module) {
    WindhawkUtils::SYMBOL_HOOK hooks[]={
        {{L"?PreparePresenter@FlyoutBase@DirectUI@@AEAAJPEAUIControl@Controls@Xaml@UI@Microsoft@ABI@@@Z"},&prepareOriginal,Prepare,true},
        {{L"?put_Child@PopupGenerated@DirectUI@@UEAAJPEAUIUIElement@Xaml@UI@Microsoft@ABI@@@Z"},&childOriginal,Child,true},
        {{L"?OnPresenterLoaded@FlyoutBase@DirectUI@@AEAAJPEAUIInspectable@@PEAUIRoutedEventArgs@Xaml@UI@Microsoft@ABI@@@Z"},&loadedOriginal,Loaded,true},
    };
    WH_HOOK_SYMBOLS_OPTIONS options{sizeof(options),nullptr,TRUE,L""};
    if (!WindhawkUtils::HookSymbols(module,hooks,ARRAYSIZE(hooks),&options) ||
        (!prepareOriginal && !childOriginal && !loadedOriginal) || unloading) return false;
    Wh_ApplyHookOperations();
    Wh_SetIntValue(L"MenuHooks",!!prepareOriginal | (!!childOriginal<<1) | (!!loadedOriginal<<2));
    Wh_SetIntValue(L"MenuHookProcess",GetCurrentProcessId());
    return true;
}

static HANDLE stopEvent, worker;
static DWORD WINAPI WaitForWinUI(void*) {
    do {
        HMODULE modules[2048];
        DWORD bytes=0;
        if (!EnumProcessModules(GetCurrentProcess(),modules,sizeof(modules),&bytes)) continue;
        for (size_t i=0;i<std::min<size_t>(bytes/sizeof(HMODULE),ARRAYSIZE(modules));i++) {
            wchar_t name[64],path[MAX_PATH];
            if (!GetModuleBaseNameW(GetCurrentProcess(),modules[i],name,ARRAYSIZE(name)) ||
                _wcsicmp(name,L"Microsoft.UI.Xaml.dll") ||
                !GetModuleFileNameW(modules[i],path,ARRAYSIZE(path)) ||
                !StrStrIW(path,L"Microsoft.WindowsAppRuntime")) continue;
            HMODULE module{};
            if (!GetModuleHandleExW(0,path,&module)) continue;
            bool installed=InstallHooks(module);
            FreeLibrary(module);
            if (!installed) Wh_Log(L"WinUI symbols unavailable; menus unchanged");
            return 0;
        }
    } while (WaitForSingleObject(stopEvent,500)==WAIT_TIMEOUT);
    return 0;
}
BOOL Wh_ModInit() {
    stopEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    return stopEvent!=nullptr;
}
void Wh_ModAfterInit() {
    worker=CreateThread(nullptr,0,WaitForWinUI,nullptr,0,nullptr);
}
void Wh_ModBeforeUninit() {
    unloading=true;
    SetEvent(stopEvent);
    if (worker) {
        WaitForSingleObject(worker,INFINITE);
        CloseHandle(worker);
    }
    CloseHandle(stopEvent);
}
void Wh_ModUninit() {
    std::unordered_set<DWORD> threads;
    {
        std::lock_guard guard(threadsMutex);
        threads.swap(menuThreads);
    }
    for (DWORD id:threads) {
        EnumThreadWindows(id,[](HWND window,LPARAM)->BOOL {
            DWORD pid=0;
            GetWindowThreadProcessId(window,&pid);
            if (pid!=GetCurrentProcessId()) return TRUE;
            return !RunFromWindowThread(window,[](PVOID){
                menus.clear();
            },nullptr);
        },0);
    }
    // A dispatcher may release a queued timer delegate after teardown.
    // Retain code only if WinRT objects are still outstanding at unload.
    if (winrt::get_module_lock()) {
        HMODULE retained{};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&Wh_ModUninit),&retained);
    }
}
