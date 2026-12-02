// Render the current widget with demonstration data, without loading Windhawk
// settings, opening subscriptions or capturing anything from the desktop.
#define NOMINMAX
#include <windows.h>

BOOL WINAPI CapturePreview(HWND, HDC, const POINT*, const SIZE*, HDC, const POINT*,
                           COLORREF, const BLENDFUNCTION*, DWORD);
LANGID WINAPI PreviewLanguage();
void WINAPI PreviewLocalTime(LPSYSTEMTIME);
#define UpdateLayeredWindow CapturePreview
#define GetUserDefaultUILanguage PreviewLanguage
#define GetLocalTime PreviewLocalTime
#include "../desktop-calendar.wh.cpp"
#undef UpdateLayeredWindow
#undef GetUserDefaultUILanguage
#undef GetLocalTime

#include <gdiplus.h>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
std::filesystem::path outputFile;
CLSID pngEncoder;
bool captured;

void AddEvent(Feed& feed, unsigned month, unsigned day, int minute,
              std::wstring title, int durationDays = 1) {
    const auto date = sys_days(year{2026} / std::chrono::month(month) / std::chrono::day(day));
    feed.events.push_back({date, date + days{durationDays}, minute, std::move(title)});
}

void LoadDemoData(View& view) {
    view.config = {100, 390, 520, 15, Mode::Compact,
        RGB(23, 29, 41), RGB(238, 244, 255), RGB(130, 217, 205),
        {{L"Trabajo", L"demo:work", RGB(130, 217, 205)},
         {L"Personal", L"demo:personal", RGB(190, 165, 255)}},
        L"", L"demo:holidays", RGB(255, 117, 117), true, true, true};
    view.width = view.config.width;
    view.height = view.config.height;
    view.dpi = 144;
    view.config.dateFormat = L"dddd, d 'de' MMMM 'de' yyyy";
    view.Select(sys_days(year{2026} / November / 9));

    Feed work{L"demo:work", {}}, personal{L"demo:personal", {}}, holidays{L"demo:holidays", {}};
    AddEvent(work, 11, 3, 600, L"Revisión del proyecto");
    AddEvent(work, 11, 5, 690, L"Preparar documentación");
    AddEvent(work, 11, 9, 570, L"Reunión de equipo");
    AddEvent(work, 11, 9, 960, L"Revisión del calendario");
    AddEvent(personal, 11, 9, 1110, L"Actividad personal");
    AddEvent(work, 11, 10, 630, L"Planificación semanal");
    AddEvent(work, 11, 11, 600, L"Entrega del proyecto");
    AddEvent(work, 11, 12, 660, L"Revisión de tareas");
    AddEvent(personal, 11, 12, 1080, L"Clase de fotografía");
    AddEvent(work, 11, 13, 720, L"Cierre de la semana");
    AddEvent(personal, 11, 14, -1, L"Excursión");
    AddEvent(personal, 11, 15, 780, L"Comida familiar");
    for (int index = 0; index < 12; ++index)
        AddEvent(work, 11, 17, 540 + index * 30, L"Tarea de ejemplo " + std::to_wstring(index + 1));
    AddEvent(work, 11, 19, 600, L"Seguimiento");
    AddEvent(personal, 11, 21, -1, L"Viaje", 2);
    AddEvent(work, 11, 24, 690, L"Organizar la próxima entrega");
    AddEvent(personal, 11, 27, 1020, L"Recordatorio");
    for (unsigned month = 1; month <= 12; ++month)
        if (month != 11) AddEvent(work, month, 12, 600, L"Revisión mensual");

    std::ifstream input(std::filesystem::path(__FILE__).parent_path() / "fixtures" / "madrid-2026.ics",
                        std::ios::binary);
    assert(input);
    const std::string calendar{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    assert(ParseCalendar(calendar, holidays));
    feeds = {std::move(work), std::move(personal), std::move(holidays)};
    view.config.weather.latitude = L"40.417";
    view.config.weather.longitude = L"-3.704";
    view.config.weather.place = L"Madrid · ejemplo";
    weatherReading = {};
    weatherReading.key = WeatherKey(view.config.weather);
    weatherReading.valid = weatherReading.details = weatherReading.daily = true;
    weatherReading.temperature = 18; weatherReading.feels = 17;
    weatherReading.high = 21; weatherReading.low = 10;
    weatherReading.humidity = 58; weatherReading.wind = 12;
    weatherReading.code = 2;
    weatherReading.fetched = system_clock::now();
}
}

LANGID WINAPI PreviewLanguage() {
    return MAKELANGID(LANG_SPANISH, SUBLANG_SPANISH_MODERN);
}

void WINAPI PreviewLocalTime(LPSYSTEMTIME local) {
    *local = {2026, 11, 1, 9, 10, 24, 0, 0};
}

BOOL WINAPI CapturePreview(HWND window, HDC, const POINT*, const SIZE* size, HDC source,
                           const POINT*, COLORREF, const BLENDFUNCTION* blend, DWORD) {
    DIBSECTION section{};
    assert(GetObjectW(GetCurrentObject(source, OBJ_BITMAP), sizeof(section), &section) == sizeof(section));
    assert(section.dsBm.bmBits && section.dsBm.bmBitsPixel == 32);
    assert(section.dsBm.bmWidth == size->cx && section.dsBm.bmHeight == size->cy);
    std::vector<DWORD> pixels(size_t(size->cx) * size->cy);
    std::memcpy(pixels.data(), section.dsBm.bmBits, pixels.size() * sizeof(DWORD));
    const auto& config = reinterpret_cast<View*>(GetWindowLongPtrW(window, GWLP_USERDATA))->config;
    const BYTE opacity = BYTE((std::clamp(config.opacity, config.transparentBackground ? 0 : 10, 100) * 255 + 50) / 100);
    assert(blend->SourceConstantAlpha == (config.transparentBackground ? 255 : opacity));
    const int backgroundAlpha = int(pixels[size_t(size->cy - 3) * size->cx + size->cx / 2] >> 24);
    assert(backgroundAlpha == (config.transparentBackground ? std::max(1, int(opacity)) : 255));
    for (auto& pixel : pixels) {
        const DWORD alpha = pixel >> 24;
        assert(((pixel >> 16) & 255) <= alpha && ((pixel >> 8) & 255) <= alpha && (pixel & 255) <= alpha);
        // Apply the whole-widget opacity that UpdateLayeredWindow normally applies.
        const auto fade = [&](DWORD channel) { return (channel * blend->SourceConstantAlpha + 127) / 255; };
        pixel = (fade(alpha) << 24) | (fade((pixel >> 16) & 255) << 16) |
                (fade((pixel >> 8) & 255) << 8) | fade(pixel & 255);
    }

    // Use the real window region to preserve its rounded corners in the PNG.
    HRGN region = CreateRectRgn(0, 0, 0, 0);
    assert(region);
    if (GetWindowRgn(window, region) != ERROR) {
        for (int y = 0; y < size->cy; ++y) for (int x = 0; x < size->cx; ++x)
            if (!PtInRegion(region, x, y)) pixels[size_t(y) * size->cx + x] = 0;
    }
    DeleteObject(region);
    Gdiplus::Bitmap bitmap(size->cx, size->cy, size->cx * 4, PixelFormat32bppPARGB,
                           reinterpret_cast<BYTE*>(pixels.data()));
    assert(bitmap.GetLastStatus() == Gdiplus::Ok);
    assert(bitmap.Save(outputFile.c_str(), &pngEncoder, nullptr) == Gdiplus::Ok);
    captured = true;
    return TRUE;
}

int wmain(int argc, wchar_t** argv) {
    assert(argc == 16);
    const std::filesystem::path directory(argv[1]);
    const Theme theme = ParseTheme(argv[2]);
    const int width = std::wcstol(argv[3], nullptr, 10);
    const int height = std::wcstol(argv[4], nullptr, 10);
    const int dpi = std::wcstol(argv[5], nullptr, 10);
    const int opacity = std::wcstol(argv[6], nullptr, 10);
    const bool backgroundOnly = std::wcscmp(argv[7], L"total") != 0;
    const int clockSize = std::wcstol(argv[8], nullptr, 10);
    const int dateSize = std::wcstol(argv[9], nullptr, 10);
    const int weatherSize = std::wcstol(argv[10], nullptr, 10);
    const bool weatherCard = std::wcscmp(argv[11], L"card") == 0;
    const int maximumHeight = std::wcstol(argv[14], nullptr, 10);
    assert(width >= 300 && width <= 1200 && height >= 390 && height <= 1100 && dpi >= 96 && dpi <= 192);
    assert(opacity >= 0 && opacity <= 100);
    assert(std::filesystem::is_directory(directory));
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token{};
    assert(Gdiplus::GdiplusStartup(&token, &startup, nullptr) == Gdiplus::Ok);
    UINT count{}, bytes{};
    assert(Gdiplus::GetImageEncodersSize(&count, &bytes) == Gdiplus::Ok);
    std::vector<BYTE> encoderData(bytes);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(encoderData.data());
    assert(Gdiplus::GetImageEncoders(count, bytes, encoders) == Gdiplus::Ok);
    bool pngFound = false;
    for (UINT index = 0; index < count; ++index) {
        if (std::wcscmp(encoders[index].MimeType, L"image/png") == 0) {
            pngEncoder = encoders[index].Clsid;
            pngFound = true;
        }
    }
    assert(pngFound);

    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    constexpr PCWSTR previewClass = L"DesktopCalendar.DocumentationPreview";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = previewClass;
    assert(RegisterClassW(&windowClass));
    const wchar_t* filenames[] = {L"vista-compacta.png", L"vista-mes.png", L"vista-semana.png",
                                  L"vista-dia.png", L"vista-ano.png"};
    for (int index = 0; index < 5; ++index) {
        View view{};
        LoadDemoData(view);
        view.config.theme = theme;
        view.config.weekStart = ParseWeekStart(argv[15]);
        view.config.opacity = opacity;
        view.config.transparentBackground = backgroundOnly;
        view.config.width = view.width = width;
        view.config.height = height;
        view.config.clockSize = clockSize;
        view.config.dateSize = dateSize;
        view.config.clockColor = argv[12];
        view.config.dateColor = argv[13];
        view.config.weather.size = weatherSize;
        view.weatherHovered = weatherCard;
        view.height = PanelHeight(view.config, width, Mode(index));
        if (maximumHeight > 0) view.height = std::min(view.height, maximumHeight);
        view.dpi = dpi;
        view.ChangeMode(Mode(index));
        outputFile = directory / filenames[index];
        HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            previewClass, L"Desktop Calendar preview", WS_POPUP, 0, 0,
            view.Scale(view.width), view.Scale(view.height), nullptr, nullptr,
            windowClass.hInstance, &view);
        assert(window);
        HRGN region = CreateRoundRectRgn(0, 0, view.Scale(view.width) + 1,
            view.Scale(view.height) + 1, view.Scale(24), view.Scale(24));
        assert(region && SetWindowRgn(window, region, FALSE));
        captured = false;
        InvalidateRect(window, nullptr, FALSE);
        Paint(window, view);
        assert(captured && std::filesystem::file_size(outputFile) > 1000);
        for (const auto& target : view.dayTargets) {
            assert(target.area.left >= Margin && target.area.right <= view.width - Margin);
            assert(target.area.top >= LayoutHeader(view.config, width).gridTop && target.area.bottom <= view.height - Margin);
            assert(target.area.right > target.area.left && target.area.bottom > target.area.top);
        }
        if (view.mode == Mode::Day) assert(view.dayTargets.empty());
        else assert(std::ranges::any_of(view.dayTargets,
            [&](const View::DayTarget& target) { return target.day == view.selected; }));
        assert(DestroyWindow(window));
        std::wcout << L"Rendered " << outputFile.filename().wstring() << L'\n';
    }
    assert(UnregisterClassW(previewClass, windowClass.hInstance));
    feeds.clear();
    Gdiplus::GdiplusShutdown(token);
}
