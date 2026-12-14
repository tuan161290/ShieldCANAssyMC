#include "pch.h"
#include "Ui/CrashGuard.h"

#include <cstring>
#include <exception>

#include <DbgHelp.h>

#include "Base/Async.h"
#include "Base/Text.h"
#include "Utility/Log/LogWorker.h"

#pragma warning(push)
#pragma warning(disable : 4819)
#include "VMException.h"
#pragma warning(pop)

// C++/WinRT đổi exception thành HRESULT ở MỌI ranh giới ABI qua winrt::to_hresult(), vốn noexcept và chỉ
// hiểu hresult_error / std::exception. Bất kỳ thứ gì khác (vd. VisionMasterSDK::CVmException lọt ra từ một
// handler) sẽ kết thúc tiến trình trong im lặng — và tiến trình này đang điều khiển servo/IO. Dồn tất cả qua
// handler này: ghi log rồi trả E_FAIL, app sống tiếp.
//
// Ba lần crash 2026-11-07 / 16 / 17 (0xC000027B trong Microsoft.UI.Xaml.dll, "The parameter is incorrect" / "Unspecified
// error") chỉ để lại một dòng "Unhandled UI exception" không nói hàm nào ném: nên mọi exception tới ranh giới, tới
// ui::Guard hay PostUi giờ được ghi kèm NƠI NÉM — địa chỉ ghi ngay (kể cả khi app sắp chết), tên hàm + file:dòng tra pdb
// cạnh exe trên luồng nền (dòng thứ hai).
namespace
{
    using Clock = std::chrono::steady_clock;

    void Log(std::string const& text)
    {
        try { sca::LogWorker::Instance().RecordLog(text, sca::LogLevel::Error, "Crash"); }
        catch (...) {}
        OutputDebugStringA((text + "\n").c_str());
    }

    // ── nơi ném ──

    HMODULE ModuleOf(void* pc)
    {
        HMODULE m = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<LPCWSTR>(pc), &m);
        return m;
    }

    std::string ModuleName(HMODULE m)
    {
        wchar_t path[MAX_PATH]{};
        if (m == nullptr || GetModuleFileNameW(m, path, MAX_PATH) == 0) return "?";
        wchar_t const* slash = wcsrchr(path, L'\\');
        return base::Narrow(slash ? slash + 1 : path);
    }

    bool IsVcRuntime(HMODULE m) { return _strnicmp(ModuleName(m).c_str(), "vcruntime", 9) == 0; }

    // Khối catch KHÔNG còn thấy nơi ném: với __CxxFrameHandler4 (mặc định MSVC x64) stack đã được gỡ trước khi khối catch
    // chạy (đã thử 2026-11-17). Nên chụp stack lúc NÉM, bằng vectored handler — chạy ở first chance, nằm trên chính các
    // khung đang ném — và giữ theo luồng. `throw;` ném lại mang object nullptr nên không ghi đè bản gốc.
    constexpr DWORD CppExceptionCode = 0xE06D7363;   // 'msc' | 0xE0000000

    struct ThrowRecord
    {
        void* Object{ nullptr };   // ExceptionInformation[1]: object exception của lần ném
        USHORT Count{ 0 };
        void* Pcs[62]{};
    };
    thread_local ThrowRecord t_throw;

    LONG CALLBACK OnFirstChance(EXCEPTION_POINTERS* info) noexcept
    {
        // Chạy cho MỌI exception của mọi luồng (kể cả SEH trong SDK VisionMaster): chỉ đọc, luôn để đi tiếp.
        const EXCEPTION_RECORD* r = info ? info->ExceptionRecord : nullptr;
        if (r == nullptr || r->ExceptionCode != CppExceptionCode || r->NumberParameters < 3) return EXCEPTION_CONTINUE_SEARCH;
        void* object = reinterpret_cast<void*>(r->ExceptionInformation[1]);
        if (object == nullptr) return EXCEPTION_CONTINUE_SEARCH;   // `throw;` — giữ stack của lần ném gốc
        t_throw.Object = object;
        t_throw.Count = RtlCaptureStackBackTrace(0, static_cast<DWORD>(std::size(t_throw.Pcs)), t_throw.Pcs, nullptr);
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

// vcruntime: bản ghi exception đang được xử lý của luồng này (dùng bởi std::current_exception).
extern "C" void** __cdecl __current_exception();

namespace
{
    /// <summary>
    /// Stack lúc ném của exception ĐANG xử lý (gọi trong khối catch); rỗng nếu bản đã chụp là của exception khác. Phần
    /// đầu là máy ném (vectored handler → ntdll → KERNELBASE!RaiseException → vcruntime!_CxxThrowException): bắt đầu sau
    /// cặp KERNELBASE → vcruntime.
    /// </summary>
    std::vector<void*> ThrowSiteFrames()
    {
        void** slot = __current_exception();
        auto* rec = slot ? static_cast<EXCEPTION_RECORD*>(*slot) : nullptr;
        void* current = rec && rec->NumberParameters >= 2 ? reinterpret_cast<void*>(rec->ExceptionInformation[1]) : nullptr;
        if (current == nullptr || current != t_throw.Object) return {};

        void* const* pcs = t_throw.Pcs;
        size_t n = t_throw.Count;
        HMODULE kernelBase = GetModuleHandleW(L"KERNELBASE.dll");
        size_t start = 0;
        for (size_t i = 0; i + 1 < n && i < 24; ++i)
            if (ModuleOf(pcs[i]) == kernelBase && IsVcRuntime(ModuleOf(pcs[i + 1])))
            {
                start = i + 2;
                break;
            }
        return std::vector<void*>(pcs + start, pcs + n);
    }

    constexpr size_t MaxFrames = 14;

    /// <summary>Dòng ghi ngay (an toàn khi app sắp bị kết thúc): exe+offset, DLL khác tên+offset.</summary>
    std::string OffsetText(std::vector<void*> const& frames)
    {
        HMODULE exe = GetModuleHandleW(nullptr);
        std::string out;
        for (size_t i = 0; i < frames.size() && i < MaxFrames; ++i)
        {
            HMODULE m = ModuleOf(frames[i]);
            auto offset = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(frames[i]) - reinterpret_cast<uintptr_t>(m));
            if (!out.empty()) out += " < ";
            out += (m == exe ? std::string("exe") : ModuleName(m)) + std::format("+0x{:X}", offset);
        }
        return out.empty() ? std::string("(throw site not recorded)") : out;
    }

    // dbghelp nạp động, khởi tạo một lần trên handle riêng (thành phần khác trong tiến trình có thể đã SymInitialize
    // GetCurrentProcess()). dbghelp không an toàn đa luồng — mọi lời gọi dưới g_symMutex.
    std::mutex g_symMutex;

    struct SymApi
    {
        decltype(&::SymFromAddrW) FromAddr{};
        decltype(&::SymGetLineFromAddrW64) LineFromAddr{};
        HANDLE Process{};
        bool Ok{};
    };

    SymApi const& Sym()
    {
        static SymApi api = [] {
            SymApi a;
            HMODULE h = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
            if (h == nullptr) return a;
            auto init = reinterpret_cast<decltype(&::SymInitializeW)>(GetProcAddress(h, "SymInitializeW"));
            auto options = reinterpret_cast<decltype(&::SymSetOptions)>(GetProcAddress(h, "SymSetOptions"));
            a.FromAddr = reinterpret_cast<decltype(&::SymFromAddrW)>(GetProcAddress(h, "SymFromAddrW"));
            a.LineFromAddr = reinterpret_cast<decltype(&::SymGetLineFromAddrW64)>(GetProcAddress(h, "SymGetLineFromAddrW64"));
            if (!init || !options || !a.FromAddr || !a.LineFromAddr) return a;
            if (!DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &a.Process, 0, FALSE,
                                 DUPLICATE_SAME_ACCESS))
                return a;
            options(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_NO_PROMPTS);
            wchar_t dir[MAX_PATH]{};
            GetModuleFileNameW(nullptr, dir, MAX_PATH);
            if (wchar_t* slash = wcsrchr(dir, L'\\')) *slash = 0;
            a.Ok = init(a.Process, dir, TRUE) != FALSE;
            return a;
        }();
        return api;
    }

    /// <summary>Dòng thứ hai (luồng nền): tên hàm + file:dòng cho khung của exe khi có pdb, DLL khác chỉ ghi tên.</summary>
    std::string SymbolText(std::vector<void*> const& frames)
    {
        std::lock_guard<std::mutex> lock(g_symMutex);
        SymApi const& sym = Sym();
        HMODULE exe = GetModuleHandleW(nullptr);
        std::string out, previous;
        int symbolized = 0;
        for (size_t i = 0; i < frames.size() && i < MaxFrames; ++i)
        {
            HMODULE m = ModuleOf(frames[i]);
            std::string item = ModuleName(m);
            if (m == exe && sym.Ok)
            {
                alignas(SYMBOL_INFOW) unsigned char buffer[sizeof(SYMBOL_INFOW) + 512 * sizeof(wchar_t)]{};
                auto* info = reinterpret_cast<SYMBOL_INFOW*>(buffer);
                info->SizeOfStruct = sizeof(SYMBOL_INFOW);
                info->MaxNameLen = 512;
                DWORD64 disp = 0;
                auto pc = static_cast<DWORD64>(reinterpret_cast<uintptr_t>(frames[i]));
                if (sym.FromAddr(sym.Process, pc, &disp, info))
                {
                    item = base::Narrow(std::wstring_view(info->Name, info->NameLen));
                    if (item.size() > 160) item = item.substr(0, 157) + "...";
                    IMAGEHLP_LINEW64 line{};
                    line.SizeOfStruct = sizeof(line);
                    DWORD lineDisp = 0;
                    if (sym.LineFromAddr(sym.Process, pc, &lineDisp, &line) && line.FileName)
                    {
                        wchar_t const* slash = wcsrchr(line.FileName, L'\\');
                        item += std::format(" ({}:{})", base::Narrow(slash ? slash + 1 : line.FileName), line.LineNumber);
                    }
                    ++symbolized;
                }
            }
            if (item == previous) continue;
            previous = item;
            if (!out.empty()) out += " < ";
            out += item;
        }
        return symbolized == 0 ? std::string() : out;
    }

    // ── giới hạn: mỗi (chỗ, lỗi) tối đa một lần / 10 s — lỗi trong nhịp timer lặp 10–30 lần mỗi giây ──

    struct Gate { Clock::time_point Last{}; int Suppressed{ 0 }; };
    std::mutex g_gateMutex;
    std::map<std::string, Gate> g_gates;

    bool Admit(std::string const& key, int& suppressed)
    {
        std::lock_guard<std::mutex> lock(g_gateMutex);
        auto now = Clock::now();
        Gate& g = g_gates[key];
        if (g.Last != Clock::time_point{} && now - g.Last < std::chrono::seconds(10))
        {
            ++g.Suppressed;
            return false;
        }
        suppressed = g.Suppressed;
        g.Suppressed = 0;
        g.Last = now;
        return true;
    }

    /// <summary>Chữ của exception đang xử lý; rỗng = huỷ thao tác (không phải lỗi, không ghi).</summary>
    std::string CurrentExceptionText()
    {
        try { throw; }
        catch (winrt::hresult_error const& e)
        {
            HRESULT code = e.code();
            if (code == HRESULT_FROM_WIN32(ERROR_CANCELLED) || code == E_ABORT) return {};
            return std::format("0x{:08X} {}", static_cast<uint32_t>(code), base::Trim(base::Narrow(e.message())));
        }
        catch (VisionMasterSDK::CVmException const& e)
        {
            return std::format("VisionMaster SDK exception 0x{:X}", static_cast<unsigned>(e.GetErrorCode()));
        }
        catch (base::OperationCanceled const&) { return {}; }
        catch (std::exception const& e) { return std::string("std::exception: ") + e.what(); }
        catch (...) { return "unknown exception"; }
    }

    int32_t __stdcall ToHresultHandler(void* /*returnAddress*/) noexcept
    {
        ui::LogCurrentException("WinRT boundary");
        try { throw; }
        catch (winrt::hresult_error const& e) { return e.code(); }
        catch (VisionMasterSDK::CVmException const&) { return E_FAIL; }
        catch (base::OperationCanceled const&) { return HRESULT_FROM_WIN32(ERROR_CANCELLED); }
        catch (...) { return E_FAIL; }
    }

    struct Installer
    {
        Installer()
        {
            AddVectoredExceptionHandler(0, OnFirstChance);
            ::winrt_to_hresult_handler = ToHresultHandler;
            std::set_terminate([] {
                Log("std::terminate called — process ends");
                try { sca::LogWorker::Instance().Flush(); } catch (...) {}
                abort();
            });
        }
    } g_installer;
}

namespace ui
{
    void LogCurrentException(char const* tag) noexcept
    {
        try
        {
            std::vector<void*> frames = ThrowSiteFrames();   // trước khi CurrentExceptionText ném lại
            std::string what = CurrentExceptionText();
            if (what.empty()) return;
            int suppressed = 0;
            if (!Admit(std::string(tag) + "|" + what, suppressed)) return;

            std::string head = std::string(tag) + ": " + what;
            if (suppressed > 0) head += std::format(" (+{} more in the last 10 s)", suppressed);
            Log(head + " — at " + OffsetText(frames));
            base::RunDetached([head, frames] {
                std::string text = SymbolText(frames);
                if (!text.empty()) Log(head + " — in " + text);
            });
        }
        catch (...) {}
    }

    void Guard(char const* tag, std::function<void()> const& fn) noexcept
    {
        try
        {
            if (fn) fn();
        }
        catch (...)
        {
            LogCurrentException(tag);
        }
    }
}
