#pragma once

#include <functional>
#include <string>

namespace ui
{
    /// <summary>
    /// Chạy <paramref name="fn"/> trong nhịp timer / việc xếp hàng trên luồng UI. Exception lọt ra khỏi những chỗ này đi
    /// thẳng tới DispatcherQueue, và XAML kết thúc app (0xC000027B) dù UnhandledException đặt Handled = true — ba lần crash
    /// 2026-11-07 / 16 / 17. Ở đây: ghi log kèm nơi ném (mỗi <paramref name="tag"/> tối đa một dòng / 10 s) rồi nuốt.
    /// </summary>
    void Guard(char const* tag, std::function<void()> const& fn) noexcept;

    /// <summary>
    /// Ghi exception ĐANG được xử lý (gọi bên trong khối catch) kèm nơi ném — stack chụp lúc ném bởi vectored handler của
    /// CrashGuard.cpp. Giới hạn như <see cref="Guard"/>.
    /// </summary>
    void LogCurrentException(char const* tag) noexcept;
}
