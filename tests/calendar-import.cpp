#include "../calendario-escritorio.wh.cpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
std::string IcalDate(sys_days day, int minute = -1, int second = 0) {
    const year_month_day date(day);
    char value[32]{};
    if (minute < 0) {
        std::snprintf(value, sizeof(value), "%04d%02u%02u", int(date.year()),
                      unsigned(date.month()), unsigned(date.day()));
    } else {
        std::snprintf(value, sizeof(value), "%04d%02u%02uT%02d%02d%02d", int(date.year()),
                      unsigned(date.month()), unsigned(date.day()), minute / 60, minute % 60, second);
    }
    return value;
}

std::string Entry(const std::string& properties) {
    return "BEGIN:VEVENT\r\n" + properties + "END:VEVENT\r\n";
}

Feed Import(const std::string& events, unsigned expectedIssues = 0) {
    Feed feed;
    assert(ParseCalendar("BEGIN:VCALENDAR\r\nVERSION:2.0\r\n" + events + "END:VCALENDAR\r\n", feed));
    if (feed.issues != expectedIssues) {
        std::cerr << "Unexpected import issues: " << feed.issues << ", expected " << expectedIssues << '\n';
        std::abort();
    }
    return feed;
}

void Has(const Feed& feed, sys_days day, int minute, std::wstring_view title, int daySpan = 1) {
    assert(std::ranges::count_if(feed.events, [&](const Event& event) {
        return event.start == day && event.minute == minute && event.title == title &&
               event.end == day + days(daySpan);
    }) == 1);
}

void TestExceptions() {
    const auto first = Today();
    const auto second = first + days{1}, third = first + days{2};
    const auto master = Entry("UID:series\r\nDTSTART:" + IcalDate(first, 540) +
        "\r\nDTEND:" + IcalDate(first, 600) + "\r\nRRULE:FREQ=DAILY;COUNT=3\r\nSUMMARY:Original\r\n");
    const auto moved = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second, 540) +
        "\r\nDTSTART:" + IcalDate(second, 660) + "\r\nSUMMARY:Moved\r\n");
    for (const auto& input : {master + moved, moved + master}) {
        const auto feed = Import(input);
        assert(feed.events.size() == 3);
        Has(feed, first, 540, L"Original"); Has(feed, second, 660, L"Moved"); Has(feed, third, 540, L"Original");
    }
    {
        const auto override = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second, 540) +
            "\r\nDTSTART:" + IcalDate(third, 660) + "\r\nSUMMARY:Moved day\r\n");
        const auto feed = Import(master + override);
        assert(feed.events.size() == 3);
        Has(feed, third, 660, L"Moved day"); Has(feed, third, 540, L"Original");
        assert(std::ranges::none_of(feed.events, [&](const Event& event) { return event.start == second; }));
    }
    const auto cancelled = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second, 540) + "\r\nSTATUS:CANCELLED\r\n");
    for (const auto& input : {master + cancelled, cancelled + master}) {
        const auto feed = Import(input);
        assert(feed.events.size() == 2);
        Has(feed, first, 540, L"Original"); Has(feed, third, 540, L"Original");
    }
    {
        const auto feed = Import(master + moved + Entry("UID:series\r\nSEQUENCE:1\r\nSTATUS:CANCELLED\r\n"));
        assert(feed.events.empty());
    }
    {
        const auto unrelated = Entry("UID:other\r\nDTSTART:" + IcalDate(second, 540) + "\r\nSUMMARY:Other series\r\n");
        const auto feed = Import(master + unrelated + moved);
        assert(feed.events.size() == 4);
        Has(feed, second, 540, L"Other series"); Has(feed, second, 660, L"Moved");
    }
    {
        const auto feed = Import(moved);
        assert(feed.events.size() == 1); Has(feed, second, 660, L"Moved");
    }
    {
        const auto base = Entry("UID:days\r\nDTSTART;VALUE=DATE:" + IcalDate(first) +
            "\r\nDTEND;VALUE=DATE:" + IcalDate(first + days{3}) + "\r\nRRULE:FREQ=WEEKLY;COUNT=2\r\nSUMMARY:Trip\r\n");
        const auto override = Entry("UID:days\r\nRECURRENCE-ID;VALUE=DATE:" + IcalDate(first + days{7}) +
            "\r\nDTSTART;VALUE=DATE:" + IcalDate(first + days{8}) + "\r\nSUMMARY:Moved trip\r\n");
        const auto feed = Import(override + base);
        assert(feed.events.size() == 2);
        Has(feed, first, -1, L"Trip", 3); Has(feed, first + days{8}, -1, L"Moved trip", 3);
    }
    {
        const auto base = Entry("UID:overnight\r\nDTSTART:" + IcalDate(first, 1380) +
            "\r\nDTEND:" + IcalDate(second, 60) + "\r\nRRULE:FREQ=DAILY;COUNT=2\r\nSUMMARY:Night\r\n");
        const auto override = Entry("UID:overnight\r\nRECURRENCE-ID:" + IcalDate(second, 1380) +
            "\r\nDTSTART:" + IcalDate(second, 1320) + "\r\n");
        const auto feed = Import(base + override);
        Has(feed, first, 1380, L"Night", 2);
        Has(feed, second, 1320, L"Night"); // Ends exactly at midnight, which is exclusive.
    }
    {
        auto base = master;
        base.insert(base.find("END:VEVENT"), "EXDATE:" + IcalDate(second, 540) + "\r\nRDATE:" + IcalDate(first, 540) + "\r\n");
        const auto feed = Import(base + moved);
        assert(feed.events.size() == 3); Has(feed, second, 660, L"Moved");
    }
    {
        const auto older = Entry("UID:series\r\nSEQUENCE:1\r\nDTSTAMP:20261128T120000Z\r\nRECURRENCE-ID:" +
            IcalDate(second, 540) + "\r\nDTSTART:" + IcalDate(second, 660) + "\r\nSUMMARY:Old\r\n");
        const auto newer = Entry("UID:series\r\nSEQUENCE:2\r\nDTSTAMP:20261127T120000Z\r\nRECURRENCE-ID:" +
            IcalDate(second, 540) + "\r\nDTSTART:" + IcalDate(second, 720) + "\r\nSUMMARY:Latest\r\n");
        for (const auto& input : {master + older + newer, newer + master + older}) {
            const auto feed = Import(input);
            assert(feed.events.size() == 3); Has(feed, second, 720, L"Latest");
        }
    }
    {
        const auto older = Entry("UID:series\r\nSEQUENCE:2\r\nDTSTAMP:20261127T120000Z\r\nRECURRENCE-ID:" +
            IcalDate(second, 540) + "\r\nDTSTART:" + IcalDate(second, 660) + "\r\nSUMMARY:Old stamp\r\n");
        const auto newer = Entry("UID:series\r\nSEQUENCE:2\r\nDTSTAMP:20261128T120000Z\r\nRECURRENCE-ID:" +
            IcalDate(second, 540) + "\r\nDTSTART:" + IcalDate(second, 720) + "\r\nSUMMARY:Latest stamp\r\n");
        const auto feed = Import(newer + master + older);
        assert(feed.events.size() == 3); Has(feed, second, 720, L"Latest stamp");
    }
    {
        const auto renamed = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second, 540) + "\r\nSUMMARY:Renamed\r\n");
        const auto feed = Import(master + renamed);
        assert(feed.events.size() == 3); Has(feed, second, 540, L"Renamed");
        const auto orphan = Import(renamed);
        assert(orphan.events.size() == 1); Has(orphan, second, 540, L"Renamed");
    }
    {
        // Different representations of the same instant must identify the same occurrence.
        const auto utc = Entry("UID:utc\r\nDTSTART:" + IcalDate(first, 540) +
            "Z\r\nRRULE:FREQ=DAILY;COUNT=2\r\nSUMMARY:UTC\r\n");
        const auto localStart = ParseDate(IcalDate(second, 540) + "Z");
        const auto override = Entry("UID:utc\r\nRECURRENCE-ID:" + IcalDate(localStart.day, localStart.minute) +
            "\r\nDTSTART:" + IcalDate(second, 660) + "Z\r\nSUMMARY:UTC moved\r\n");
        const auto feed = Import(utc + override);
        assert(feed.events.size() == 2);
        const auto expected = ParseDate(IcalDate(second, 660) + "Z");
        Has(feed, expected.day, expected.minute, L"UTC moved");
    }
    {
        const auto latest = Entry("UID:series\r\nSEQUENCE:3\r\nRECURRENCE-ID:" + IcalDate(second, 540) +
            "\r\nSTATUS:CANCELLED\r\n");
        const auto feed = Import(master + latest + moved);
        assert(feed.events.size() == 2);
    }
    {
        const auto future = Entry("UID:series\r\nRECURRENCE-ID;RANGE=THISANDFUTURE:" + IcalDate(second, 540) +
            "\r\nDTSTART:" + IcalDate(second, 660) + "\r\nSUMMARY:Future\r\n");
        const auto feed = Import(future + master);
        assert(feed.events.size() == 3);
        Has(feed, first, 540, L"Original"); Has(feed, second, 660, L"Future"); Has(feed, third, 660, L"Future");
        const auto separate = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(third, 540) +
            "\r\nDTSTART:" + IcalDate(third, 780) + "\r\nSUMMARY:Separate\r\n");
        const auto separateFeed = Import(master + future + separate);
        assert(separateFeed.events.size() == 3); Has(separateFeed, third, 780, L"Separate");
    }
    {
        const auto future = Entry("UID:series\r\nRECURRENCE-ID;RANGE=THISANDFUTURE:" + IcalDate(second, 540) + "\r\nSTATUS:CANCELLED\r\n");
        const auto feed = Import(future + master);
        assert(feed.events.size() == 1); Has(feed, first, 540, L"Original");
    }
    {
        const auto base = Entry("UID:range-days\r\nDTSTART;VALUE=DATE:" + IcalDate(first) +
            "\r\nDTEND;VALUE=DATE:" + IcalDate(second) + "\r\nRRULE:FREQ=DAILY;COUNT=3\r\nSUMMARY:Day\r\n");
        const auto future = Entry("UID:range-days\r\nRECURRENCE-ID;VALUE=DATE;RANGE=THISANDFUTURE:" + IcalDate(second) +
            "\r\nDTSTART;VALUE=DATE:" + IcalDate(second + days{1}) + "\r\nDTEND;VALUE=DATE:" +
            IcalDate(second + days{3}) + "\r\nSUMMARY:Longer day\r\n");
        const auto feed = Import(base + future);
        assert(feed.events.size() == 3);
        Has(feed, first, -1, L"Day");
        Has(feed, second + days{1}, -1, L"Longer day", 2);
        Has(feed, third + days{1}, -1, L"Longer day", 2);
    }
    {
        const auto future = Entry("UID:series\r\nRECURRENCE-ID;RANGE=THISANDFUTURE:" + IcalDate(second, 540) +
            "\r\nDTSTART:" + IcalDate(second, 660) + "\r\nSUMMARY:First range\r\n");
        const auto later = Entry("UID:series\r\nRECURRENCE-ID;RANGE=THISANDFUTURE:" + IcalDate(third, 540) +
            "\r\nDTSTART:" + IcalDate(third, 780) + "\r\nSUMMARY:Second range\r\n");
        const auto feed = Import(later + master + future);
        assert(feed.events.size() == 3);
        Has(feed, second, 660, L"First range"); Has(feed, third, 780, L"Second range");
    }
    {
        // US DST changes while European local time is still on winter time.
        const int y = int(year_month_day(first).year());
        const sys_days marchOne = year{y}/March/1;
        const auto dst = marchOne + days{(7 - weekday(marchOne).c_encoding()) % 7 + 7};
        const auto origin = dst - days{2};
        const auto base = Entry("UID:dst\r\nDTSTART;TZID=America/New_York:" + IcalDate(origin, 540) +
            "\r\nRRULE:FREQ=DAILY;COUNT=5\r\nSUMMARY:DST\r\n");
        const auto override = Entry("UID:dst\r\nRECURRENCE-ID;TZID=America/New_York;RANGE=THISANDFUTURE:" +
            IcalDate(origin + days{1}, 540) + "\r\nDTSTART;TZID=America/New_York:" +
            IcalDate(origin + days{1}, 660) + "\r\nSUMMARY:Shifted DST\r\n");
        const auto feed = Import(base + override);
        assert(feed.events.size() == 5);
        for (int index = 0; index < 5; ++index) {
            const auto expected = ParseDate(IcalDate(origin + days(index), index ? 660 : 540), "America/New_York");
            assert(expected.valid); Has(feed, expected.day, expected.minute, index ? L"Shifted DST" : L"DST");
        }
    }
    {
        const auto bad = Entry("UID:series\r\nRECURRENCE-ID:invalid\r\nDTSTART:" + IcalDate(second, 660) + "\r\n");
        const auto feed = Import(master + bad, UnsupportedException);
        assert(feed.events.size() == 3); Has(feed, second, 540, L"Original");
    }
    {
        const auto bad = Entry("RECURRENCE-ID:" + IcalDate(second, 540) + "\r\nDTSTART:" + IcalDate(second, 660) + "\r\n");
        const auto feed = Import(master + bad, UnsupportedException);
        assert(feed.events.size() == 3);
    }
    {
        const auto bad = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second) + "\r\nSTATUS:CANCELLED\r\n");
        const auto feed = Import(master + bad, UnsupportedException);
        assert(feed.events.size() == 3);
    }
    {
        const auto bad = Entry("UID:series\r\nRECURRENCE-ID:" + IcalDate(second, 540) + "\r\nDTSTART:invalid\r\n");
        const auto feed = Import(master + bad, UnsupportedDate | UnsupportedException);
        assert(feed.events.size() == 3); Has(feed, second, 540, L"Original");
    }
    {
        // A high-volume expansion must fail, so the previous valid feed can be retained.
        std::string input = "BEGIN:VCALENDAR\r\n";
        for (int index = 0; index < 31; ++index)
            input += Entry("UID:limit" + std::to_string(index) + "\r\nDTSTART:" + IcalDate(first - days{100}, 540) +
                           "\r\nRRULE:FREQ=DAILY;COUNT=1000\r\n");
        input += "END:VCALENDAR\r\n";
        Feed feed;
        assert(!ParseCalendar(input, feed));
        assert(feed.events.size() <= MaxEvents);
    }
    std::cout << "PASS: recurrence replacements, cancellations, ordering, revisions, all-day, ranges, DST and limits\n";
}

void TestHeader() {
    SYSTEMTIME local{};
    local.wHour = 15; local.wMinute = 38; local.wMonth = 11; local.wYear = 2026;
    View view;
    for (Mode mode : {Mode::Compact, Mode::Month, Mode::Week, Mode::Day, Mode::Year}) {
        view.ChangeMode(mode); view.Select(sys_days(year{2026}/December/31));
        assert(HeaderClock(local, view.month) == L"15:38 Diciembre 2026");
        view.Navigate(1);
        assert(HeaderClock(local, view.month) == (mode == Mode::Year ? L"15:38 Diciembre 2027" : L"15:38 Enero 2027"));
    }
    HDC dc = CreateCompatibleDC(nullptr); assert(dc);
    for (int dpi : {96, 120, 144, 192}) for (int width : {300, 320, 390, 500, 1200}) {
        for (unsigned month = 1; month <= 12; ++month) {
            const auto text = HeaderClock(local, year{2027}/std::chrono::month(month));
            const int available = MulDiv(width - 2 * Margin, dpi, 96);
            HFONT font = CreateHeaderFont(dc, text, available, dpi); assert(font);
            const auto old = SelectObject(dc, font);
            SIZE extent{};
            assert(GetTextExtentPoint32W(dc, text.data(), int(text.size()), &extent));
            assert(extent.cx <= available);
            assert(extent.cy <= MulDiv(36, dpi, 96));
            if (width >= 390) {
                LOGFONTW description{};
                assert(GetObjectW(font, sizeof(description), &description));
                assert(-description.lfHeight == MulDiv(24, dpi, 96));
            }
            SelectObject(dc, old); DeleteObject(font);
        }
    }
    DeleteDC(dc);
    std::cout << "PASS: full month names, all views, year changes and header font sizing\n";
}

void TestOverflow() {
    for (int count = 0; count <= 150; ++count) for (int slots = 0; slots <= 20; ++slots) {
        for (bool fits : {false, true}) {
            const auto layout = LayoutEventCell(count, std::min(count, slots), fits);
            assert(layout.visible >= 0 && layout.visible <= slots);
            assert(layout.hidden >= 0 && layout.visible + layout.hidden == count);
            assert(layout.visible + int(layout.counterOnOwnRow) <= slots);
            if (count <= slots) assert(layout.visible == count && layout.hidden == 0);
        }
    }
    assert(LayoutEventCell(3, 2, true).hidden == 1);
    assert(LayoutEventCell(4, 2, true).hidden == 2);
    assert(LayoutEventCell(5, 2, true).hidden == 3);
    std::cout << "PASS: hidden-event counts and reserved counter rows\n";
}

void TestToolbarAndLock() {
    HDC dc = CreateCompatibleDC(nullptr); assert(dc);
    for (int dpi : {96, 120, 144, 192}) {
        HFONT small = CreateFontW(-MulDiv(12, dpi, 96), 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
        HFONT tiny = CreateFontW(-MulDiv(10, dpi, 96), 0, 0, 0, FW_NORMAL, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
        const auto old = SelectObject(dc, small);
        for (int width = 300; width <= 1200; ++width) {
            const auto layout = LayoutToolbar(width);
            assert(layout.Tab(4).right + 6 == layout.previous.left);
            assert(layout.lock.right == width - Margin);
            assert(layout.previous.right == layout.today.left);
            assert(layout.today.right == layout.next.left);
            assert(layout.next.right == layout.refresh.left);
            assert(layout.refresh.right < layout.lock.left);
            for (int index = 0; index < 5; ++index) {
                const auto area = layout.Tab(index);
                assert(area.right > area.left);
                assert(area.top == layout.previous.top && area.bottom == layout.lock.bottom);
                SIZE extent{};
                SelectObject(dc, small);
                assert(GetTextExtentPoint32W(dc, ModeNames[index], int(std::wcslen(ModeNames[index])), &extent));
                const int available = MulDiv(area.right - area.left - 2, dpi, 96);
                if (extent.cx > available) {
                    SelectObject(dc, tiny);
                    assert(GetTextExtentPoint32W(dc, ShortModeNames[index], int(std::wcslen(ShortModeNames[index])), &extent));
                }
                if (extent.cx > available)
                    std::cerr << "Toolbar label overflow: width=" << width << " dpi=" << dpi << " tab=" << index
                              << " text=" << extent.cx << " available=" << available << '\n';
                assert(extent.cx <= available);
            }
        }
        SelectObject(dc, old); DeleteObject(small); DeleteObject(tiny);
    }
    DeleteDC(dc);

    // Exercise the real window procedure on an invisible test window.
    const HINSTANCE module = GetModuleHandleW(nullptr);
    constexpr PCWSTR testClass = L"CalendarDesktop.InteractionTests";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = module;
    windowClass.lpszClassName = testClass;
    assert(RegisterClassW(&windowClass));
    View view;
    view.Select(sys_days(year{2026}/November/15));
    HWND window = CreateWindowExW(0, testClass, L"", WS_POPUP, 0, 0, 390, 454,
        nullptr, nullptr, module, &view);
    assert(window);
    const auto layout = LayoutToolbar(view.width);
    auto click = [&](const RECT& area) {
        WindowProc(window, WM_LBUTTONUP, 0, MAKELPARAM((area.left + area.right) / 2, (area.top + area.bottom) / 2));
    };
    auto wheel = [&] {
        POINT point{100, 120}; ClientToScreen(window, &point);
        WindowProc(window, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), MAKELPARAM(point.x, point.y));
    };
    click(layout.previous);
    assert(view.month == year{2026}/October);
    click(layout.lock); assert(view.interactionLocked);
    const auto selected = view.selected;
    const auto mode = view.mode;
    click(layout.next); click(layout.today); click(layout.refresh); click(layout.Tab(4)); wheel();
    assert(view.selected == selected && view.mode == mode);
    view.dayTargets.push_back({{30, 120, 60, 150}, selected + days{7}});
    click(view.dayTargets.front().area);
    assert(view.selected == selected);
    POINT title{100, 20}; ClientToScreen(window, &title);
    const auto titlePoint = MAKELPARAM(title.x, title.y);
    assert(WindowProc(window, WM_NCHITTEST, 0, titlePoint) == HTCLIENT);
    click(layout.lock); assert(!view.interactionLocked);
    assert(WindowProc(window, WM_NCHITTEST, 0, titlePoint) == HTCAPTION);
    click(layout.next); assert(view.month == year{2026}/November);
    click(layout.Tab(4)); assert(view.mode == Mode::Year);
    wheel(); assert(view.month == year{2025}/November);
    DestroyWindow(window);
    assert(UnregisterClassW(testClass, module));
    std::cout << "PASS: toolbar bounds and labels, lock/unlock, wheel, clicks and dragging\n";
}

void TestCompactIndicators() {
    assert(CompactRowHeight(454) > 27);
    assert(CompactRowHeight(390) >= 27);
    assert(CompactRowHeight(1100) == 36);
    for (int width : {300, 390, 500, 1200}) for (int height : {390, 454, 750, 1100}) {
        const int cellWidth = (width - 2 * Margin) / 7;
        const int rowHeight = CompactRowHeight(height);
        assert(GridTop + 23 + 6 * rowHeight + 2 + 28 + 36 <= height - Margin);
        for (int count = 0; count <= 150; ++count) {
            const auto layout = LayoutCompactIndicators(cellWidth, rowHeight, count, 16);
            assert(layout.visible >= 0 && layout.hidden >= 0);
            assert(layout.visible + layout.hidden == count);
            assert(layout.visible + layout.badgeSlots <= layout.columns * layout.rows);
            assert(layout.columns * 7 - 3 <= cellWidth - 2);
            assert(22 + (layout.rows - 1) * 6 + 3 <= rowHeight);
        }
    }
    const auto multipleRows = LayoutCompactIndicators((390 - 2 * Margin) / 7, CompactRowHeight(454), 10);
    assert(multipleRows.rows >= 2 && multipleRows.visible == 10 && multipleRows.hidden == 0);
    std::cout << "PASS: taller compact cells, multi-row event dots and remaining-event counts\n";
}

void TestMadridHolidays() {
    const auto path = std::filesystem::path(__FILE__).parent_path() / "fixtures" / "madrid-2026.ics";
    std::ifstream file(path, std::ios::binary);
    assert(file);
    const std::string calendar((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    Feed feed;
    assert(ParseCalendar(calendar, feed));
    assert(feed.issues == 0);
    assert(feed.name == L"Festivos Madrid 2026");
    assert(feed.events.size() == 14);
    Has(feed, sys_days(year{2026}/May/15), -1, L"San Isidro Labrador");
    Has(feed, sys_days(year{2026}/November/9), -1, L"Nuestra Señora de la Almudena");
    Settings settings{};
    settings.municipality = L"28079";
    const auto sources = SourcesForYear(settings, 2026);
    assert(sources.size() == 3);
    assert(sources.front().url == L"https://festivos.io/v1/2026/municipio/28079.ics");
    std::cout << "PASS: published Madrid holidays, municipality routing, San Isidro and Almudena\n";
}

void TestRefreshAnimation() {
    HDC destination = CreateCompatibleDC(nullptr); assert(destination);
    for (int dpi : {96, 120, 144, 192}) {
        Surface image(destination, 80, 80), mask(destination, 80, 80);
        assert(image.pixels && mask.pixels);
        HFONT font = CreateFontW(-MulDiv(22, dpi, 96), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0,
            DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
        assert(font);
        const RECT area{14, 14, 14 + MulDiv(22, dpi, 96), 14 + MulDiv(ToolbarHeight, dpi, 96)};
        auto render = [&](unsigned frame) {
            std::fill_n(image.pixels, 80 * 80, DWORD{});
            std::fill_n(mask.pixels, 80 * 80, DWORD{});
            DrawRefreshIcon(image.dc, mask.dc, area, RGB(130, 217, 205), font, frame);
            GdiFlush();
            int painted = 0;
            for (int y = 0; y < 80; ++y) for (int x = 0; x < 80; ++x) {
                const auto index = y * 80 + x;
                if (image.pixels[index] & 0xFFFFFF) {
                    ++painted;
                    assert(PtInRect(&area, POINT{x, y}));
                    assert(mask.pixels[index] & 0xFFFFFF);
                }
                if (!PtInRect(&area, POINT{x, y})) assert(!(mask.pixels[index] & 0xFFFFFF));
            }
            assert(painted > 20);
            assert(GetGraphicsMode(image.dc) == GM_COMPATIBLE);
            return std::vector<DWORD>(image.pixels, image.pixels + 80 * 80);
        };
        const auto resting = render(0);
        assert(render(5) != resting);
        assert(render(RefreshAnimationFrames) == resting);
        DeleteObject(font);
    }
    DeleteDC(destination);

    constexpr PCWSTR testClass = L"CalendarDesktop.RefreshTests";
    const HINSTANCE module = GetModuleHandleW(nullptr);
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = module;
    windowClass.lpszClassName = testClass;
    assert(RegisterClassW(&windowClass));
    View view;
    view.interactionLocked = true;
    const auto selected = view.selected;
    HWND window = CreateWindowExW(0, testClass, L"", WS_POPUP, 0, 0, 390, 454,
        nullptr, nullptr, module, &view);
    assert(window);
    refreshing = false;
    WindowProc(window, RefreshMessage, 0, 0);
    assert(!view.refreshAnimating && view.refreshFrame == 0);
    refreshing = true;
    WindowProc(window, RefreshMessage, 0, 0);
    assert(view.refreshAnimating);
    for (unsigned frame = 1; frame <= RefreshAnimationFrames; ++frame) {
        WindowProc(window, WM_TIMER, RefreshAnimationTimerId, 0);
        assert(view.refreshFrame == frame % RefreshAnimationFrames);
    }
    assert(view.selected == selected && view.interactionLocked);
    refreshing = false;
    WindowProc(window, RefreshMessage, 0, 0);
    assert(!view.refreshAnimating && view.refreshFrame == 0);
    WindowProc(window, WM_TIMER, RefreshAnimationTimerId, 0);
    assert(!view.refreshAnimating && view.refreshFrame == 0);
    DestroyWindow(window);
    assert(UnregisterClassW(testClass, module));
    std::cout << "PASS: rotating refresh icon, clipping/masks, timer lifecycle and locked-calendar updates\n";
}
}

int main() {
    TestExceptions();
    TestHeader();
    TestOverflow();
    TestToolbarAndLock();
    TestCompactIndicators();
    TestMadridHolidays();
    TestRefreshAnimation();
}
