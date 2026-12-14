#include "pch.h"
#include "App.xaml.h"
#include "MainWindow.xaml.h"

#include <dwmapi.h>

#include "Ui/AppHost.h"
#include "Ui/UiUtil.h"

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;

namespace winrt::ShieldCanAssy::implementation
{
    App::App()
    {
        // Đối tượng Xaml không được gọi InitializeComponent trong hàm dựng.
        // Xem https://github.com/microsoft/cppwinrt/tree/master/nuget#initializecomponent
        // Handled chỉ cứu được lỗi từ handler sự kiện nhập liệu. Lỗi trong nhịp layout/render của XAML (CXcpDispatcher::Tick)
        // đi đường "final" → FailFastWithStowedExceptions dù Handled = true (dump 2026-11-16/17) — các handler chạy trong
        // nhịp đó tự chặn bằng ui::Guard. Mã HRESULT ghi kèm để khớp với Event Log / WER.
        UnhandledException([](Windows::Foundation::IInspectable const&, UnhandledExceptionEventArgs const& e) {
            e.Handled(true);
            ui::AppHost::OnUnhandledUiException(std::format("0x{:08X} {}", static_cast<uint32_t>(e.Exception()), ui::U8(e.Message())));
        });
    }

    void App::OnLaunched(LaunchActivatedEventArgs const&)
    {
        ui::InitDispatcher(Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread());

        if (!ui::AppHost::Startup())
        {
            Exit();
            return;
        }

        window = make<MainWindow>();
        if (ui::AppHost::Options().ScreenshotDir.empty())
        {
            // Giấu khỏi màn hình tới khi đã phóng to và vẽ xong dashboard (MainWindow::OnRootLoaded): không có khung xám cỡ
            // mặc định lúc mới mở. Vẫn Activate bình thường, XAML vẫn dựng và vẽ.
            HWND hwnd{};
            window.as<::IWindowNative>()->get_WindowHandle(&hwnd);
            BOOL cloak = TRUE;
            DwmSetWindowAttribute(hwnd, DWMWA_CLOAK, &cloak, sizeof cloak);
            window.Activate();
        }
        else
        {
            // Chụp màn hình tự động: máy phát triển là máy người dùng đang làm việc — cửa sổ đặt ngoài
            // màn hình và không giành focus.
            window.AppWindow().MoveAndResize({ -30000, -30000, 1600, 1000 });
            window.AppWindow().Show(false);
        }
    }
}
