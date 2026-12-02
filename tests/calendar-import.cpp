#define NOMINMAX
#include <windows.h>

DWORD WINAPI TestEnumDynamicTimeZoneInformation(DWORD, PDYNAMIC_TIME_ZONE_INFORMATION);
BOOL WINAPI TestTzSpecificLocalTimeToSystemTimeEx(const DYNAMIC_TIME_ZONE_INFORMATION*,
                                                const SYSTEMTIME*, LPSYSTEMTIME);
LANGID WINAPI TestGetUserDefaultUILanguage();
int TestGetIntSetting(PCWSTR, ...);
PCWSTR TestGetStringSetting(PCWSTR, ...);
void TestFreeStringSetting(PCWSTR);
int TestGetIntValue(PCWSTR, int);
BOOL TestSetIntValue(PCWSTR, int);
void WINAPI TestGetLocalTime(LPSYSTEMTIME);
#define EnumDynamicTimeZoneInformation TestEnumDynamicTimeZoneInformation
#define TzSpecificLocalTimeToSystemTimeEx TestTzSpecificLocalTimeToSystemTimeEx
#define GetUserDefaultUILanguage TestGetUserDefaultUILanguage
#define Wh_GetIntSetting TestGetIntSetting
#define Wh_GetStringSetting TestGetStringSetting
#define Wh_FreeStringSetting TestFreeStringSetting
#define Wh_GetIntValue TestGetIntValue
#define Wh_SetIntValue TestSetIntValue
#define GetLocalTime TestGetLocalTime
#include "../desktop-calendar.wh.cpp"
#undef EnumDynamicTimeZoneInformation
#undef TzSpecificLocalTimeToSystemTimeEx
#undef GetUserDefaultUILanguage
#undef Wh_GetIntSetting
#undef Wh_GetStringSetting
#undef Wh_FreeStringSetting
#undef Wh_GetIntValue
#undef Wh_SetIntValue
#undef GetLocalTime

#include <cassert>
#include <cstdarg>
#include <filesystem>
#include <fstream>
#include <iostream>

unsigned enumerationCalls, conversionCalls, cancelOnConversion;
bool missingTimeZone;
std::map<std::wstring, std::wstring> testStringSettings;
std::map<std::wstring, int> testIntSettings, testStoredValues;
bool fixedClock = false;
SYSTEMTIME fixedLocal{};
void WINAPI TestGetLocalTime(LPSYSTEMTIME value) { if (fixedClock) *value = fixedLocal; else GetLocalTime(value); }
int TestGetIntValue(PCWSTR key, int fallback) { auto found = testStoredValues.find(key); return found == testStoredValues.end() ? fallback : found->second; }
BOOL TestSetIntValue(PCWSTR key, int value) { testStoredValues[key] = value; return TRUE; }

int TestGetIntSetting(PCWSTR key, ...) {
    const auto found = testIntSettings.find(key);
    return found == testIntSettings.end() ? 0 : found->second;
}

PCWSTR TestGetStringSetting(PCWSTR key, ...) {
    wchar_t formatted[256]{};
    va_list args; va_start(args, key);
    const int size = std::vswprintf(formatted, std::size(formatted), key, args);
    va_end(args);
    assert(size >= 0);
    const auto found = testStringSettings.find(formatted);
    return found == testStringSettings.end() ? L"" : found->second.c_str();
}

void TestFreeStringSetting(PCWSTR) {}

DWORD WINAPI TestEnumDynamicTimeZoneInformation(DWORD index, PDYNAMIC_TIME_ZONE_INFORMATION zone) {
    ++enumerationCalls;
    return missingTimeZone ? ERROR_NO_MORE_ITEMS : EnumDynamicTimeZoneInformation(index, zone);
}

BOOL WINAPI TestTzSpecificLocalTimeToSystemTimeEx(const DYNAMIC_TIME_ZONE_INFORMATION* zone,
                                                const SYSTEMTIME* local, LPSYSTEMTIME utc) {
    if (++conversionCalls == cancelOnConversion) assert(SetEvent(stopEvent));
    return TzSpecificLocalTimeToSystemTimeEx(zone, local, utc);
}

LANGID WINAPI TestGetUserDefaultUILanguage() {
    wchar_t language[8]{};
    GetEnvironmentVariableW(L"DESKTOP_CALENDAR_TEST_LANGUAGE", language, int(std::size(language)));
    return MAKELANGID(std::wcscmp(language, L"es") == 0 ? LANG_SPANISH : LANG_ENGLISH, SUBLANG_DEFAULT);
}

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

void TestTimeZonesAndCancellation() {
    const auto day = Today() - days{366};
    const auto series = Entry("UID:cached\r\nDTSTART;TZID=Europe/Madrid:" + IcalDate(day, 540) +
        "\r\nDTEND;TZID=Europe/Madrid:" + IcalDate(day, 600) +
        "\r\nRRULE:FREQ=DAILY;COUNT=1098;UNTIL=" + IcalDate(day + days{1097}, 540) +
        "\r\nRDATE;TZID=Europe/Madrid:" + IcalDate(day + days{3}, 540) +
        "\r\nEXDATE;TZID=Europe/Madrid:" + IcalDate(day + days{4}, 540) + "\r\n");
    const auto override = Entry("UID:cached\r\nRECURRENCE-ID;TZID=Europe/Madrid:" + IcalDate(day + days{5}, 540) +
        "\r\nDTSTART;TZID=Europe/Madrid:" + IcalDate(day + days{5}, 660) + "\r\n");
    enumerationCalls = conversionCalls = 0;
    TimeZoneCache cache;
    assert(ParseDate(IcalDate(day, 540), cache, "Europe/Madrid").valid);
    const auto oneLookup = enumerationCalls;
    assert(oneLookup > 0 && cache.size() == 1);
    auto feed = Import(series + override);
    assert(feed.events.size() == 1097);
    assert(conversionCalls > 1098);
    assert(enumerationCalls == 2 * oneLookup); // One lookup for the entire parse.
    Import(series + override);
    assert(enumerationCalls == 3 * oneLookup); // Each parse owns a fresh cache.

    missingTimeZone = true;
    cache.clear();
    enumerationCalls = 0;
    for (int index = 0; index < 100; ++index)
        assert(!ParseDate(IcalDate(day, 540), cache, "Europe/Madrid").valid);
    assert(enumerationCalls == 1); // A missing Windows zone is also cached.
    missingTimeZone = false;

    stopEvent = CreateEventW(nullptr, TRUE, TRUE, nullptr);
    assert(stopEvent);
    Feed cancelled;
    const auto body = "BEGIN:VCALENDAR\r\n" + series + "END:VCALENDAR\r\n";
    assert(!ParseCalendar(body, cancelled) && cancelled.events.empty());
    assert(ResetEvent(stopEvent));
    conversionCalls = 0;
    cancelOnConversion = 300;
    assert(!ParseCalendar(body, cancelled));
    assert(StopRequested() && conversionCalls < 600);
    assert(!(cancelled.issues & UnsupportedRule));

    // Cancellation during the component-reading phase, before expansion begins.
    assert(ResetEvent(stopEvent));
    conversionCalls = 0;
    cancelOnConversion = 300;
    std::string components = "BEGIN:VCALENDAR\r\n";
    for (int index = 0; index < 2000; ++index)
        components += Entry("DTSTART;TZID=Europe/Madrid:" + IcalDate(day, 540) + "\r\n");
    components += "END:VCALENDAR\r\n";
    Feed stoppedComponents;
    assert(!ParseCalendar(components, stoppedComponents));
    assert(StopRequested() && conversionCalls < 600 && stoppedComponents.events.empty());
    cancelOnConversion = 0;
    assert(CloseHandle(stopEvent));
    stopEvent = nullptr;
    Import(series + override); // Cancellation does not poison a subsequent parse.
    std::cout << "PASS: per-parse time-zone cache, failed lookups and cancellation during reading/expansion\n";
}

void TestLocalization() {
    for (PCWSTR locale : {L"en-US", L"es-ES", L"fr-FR", L"ja-JP"}) {
        const auto months = LocaleNames(LOCALE_SMONTHNAME1, EnglishMonths, locale);
        const auto weekdays = LocaleNames(LOCALE_SSHORTESTDAYNAME1, EnglishWeekdays, locale);
        for (size_t index = 0; index < months.size(); ++index) {
            wchar_t expected[128]{};
            assert(GetLocaleInfoEx(locale, LOCALE_SMONTHNAME1 + LCTYPE(index), expected, 128));
            assert(months[index] == expected);
        }
        for (size_t index = 0; index < weekdays.size(); ++index) {
            wchar_t expected[128]{};
            assert(GetLocaleInfoEx(locale, LOCALE_SSHORTESTDAYNAME1 + LCTYPE(index), expected, 128));
            assert(weekdays[index] == expected);
        }
    }
    assert(LocaleNames(LOCALE_SMONTHNAME1, EnglishMonths, L"invalid-locale")[0] == L"January");
    const bool spanish = PRIMARYLANGID(TestGetUserDefaultUILanguage()) == LANG_SPANISH;
    assert(std::wstring(UiText(L"Today", L"Hoy")) == (spanish ? L"Hoy" : L"Today"));
    assert(EventTitle("") == (spanish ? L"Sin título" : L"Untitled"));
    assert(std::wstring(ModeNames[1]) == (spanish ? L"Mes" : L"Month"));
    Settings settings{};
    assert(SourcesForYear(settings, 2026).empty());
    settings.municipality = L"28079";
    assert(SourcesForYear(settings, 2026)[0].name == (spanish ? L"Festivo" : L"Holiday"));
    std::cout << "PASS: locale month/weekdays, English fallback, localized labels and network-off defaults\n";
}

void TestHeader() {
    SYSTEMTIME local{};
    local.wHour = 15; local.wMinute = 38; local.wDay = 1; local.wMonth = 12; local.wYear = 2026;
    assert(HeaderClock(local) == L"15:38");
    Settings config{};
    assert(HeaderDate(local, config, L"es-ES") == L"martes, 1 diciembre 2026");
    config.dateFormat = L"dddd, d 'de' MMMM 'de' yyyy";
    assert(HeaderDate(local, config, L"es-ES") == L"martes, 1 de diciembre de 2026");
    config.dateFormat = L"dd/MM/yyyy";
    assert(HeaderDate(local, config, L"en-US") == L"01/12/2026");
    config.dateFormat = L"'Mi calendario · 'ddd d";
    const auto custom = HeaderDate(local, config, L"es-ES");
    assert(custom.starts_with(L"Mi calendario · ") && custom.ends_with(L" 1"));
    config.dateFormat = L"MMMM yyyy";
    assert(HeaderDate(local, config, L"en-US") == L"December 2026");
    View view;
    for (Mode mode : {Mode::Compact, Mode::Month, Mode::Week, Mode::Day, Mode::Year}) {
        view.ChangeMode(mode); view.Select(sys_days(year{2026}/December/31));
        assert(HeaderClock(local) == L"15:38");
        view.Navigate(1);
        assert(HeaderDate(local, config, L"en-US") == L"December 2026");
    }
    HDC dc = CreateCompatibleDC(nullptr); assert(dc);
    for (int dpi : {96, 120, 144, 192}) for (int width : {300, 320, 390, 500, 1200}) {
        for (int clockSize : {12, 28, 48}) for (int dateSize : {10, 16, 28}) for (int weatherSize : {10, 14, 28}) {
            config.showClock = true; config.clockSize = clockSize; config.dateSize = dateSize;
            config.weather.size = weatherSize; config.height = 390;
            const auto header = LayoutHeader(config, width);
            assert(header.weather.right < header.date.left && header.date.right < header.clock.left);
            assert(header.clock.right == width - Margin && header.weather.left == Margin);
            assert(header.date.top == header.clock.top && header.date.top == header.weather.top);
            assert(header.date.bottom == header.clock.bottom && header.date.bottom == header.weather.bottom);
            assert(header.date.bottom + 4 == header.period.top);
            assert(header.date.right > header.date.left);
            assert(header.period.bottom < header.toolbarTop);
            assert(header.gridTop > header.toolbarTop + ToolbarHeight);
            const int height = PanelHeight(config, width);
            assert(header.gridTop + 23 + 6 * CompactRowHeight(height, header.gridTop) + 66 <= height - Margin);
            const std::pair<std::wstring, RECT> labels[] = {
                {HeaderClock(local), header.clock}, {HeaderDate(local, config), header.date}};
            for (int index = 0; index < 2; ++index) {
                const auto& [text, area] = labels[index];
                const int available = MulDiv(area.right - area.left, dpi, 96);
                HFONT font = CreateHeaderFont(dc, text, available, dpi, index ? dateSize : clockSize); assert(font);
                const auto old = SelectObject(dc, font);
                SIZE extent{};
                assert(GetTextExtentPoint32W(dc, text.data(), int(text.size()), &extent));
                assert(extent.cx <= available);
                assert(extent.cy <= MulDiv(area.bottom - area.top, dpi, 96));
                SelectObject(dc, old); DeleteObject(font);
            }
        }
    }
    DeleteDC(dc);
    std::cout << "PASS: editable date formats, current date, independent font sizes, DPI and non-overlapping header\n";
}

void TestFamilyLayouts() {
    const auto overlap = [](const RECT& a, const RECT& b) {
        RECT area{}; return IntersectRect(&area, &a, &b) != FALSE;
    };
    for (int themeIndex = 0; themeIndex < int(Theme::Count); ++themeIndex) {
        const auto theme = Theme(themeIndex);
        for (int width : {300, 390, 640, 1200}) for (int size : {12, 28, 48}) {
            Settings config{};
            config.theme = theme; config.showClock = true; config.clockSize = size;
            config.dateSize = size == 48 ? 28 : 16; config.weather.size = size == 48 ? 28 : 14;
            const auto header = LayoutHeader(config, width);
            const auto toolbar = LayoutToolbar(width, header, theme);
            std::vector<RECT> areas{toolbar.previous, toolbar.today, toolbar.next, toolbar.refresh, toolbar.lock};
            for (int index = 0; index < 5; ++index) areas.push_back(toolbar.Tab(index));
            for (size_t i = 0; i < areas.size(); ++i) {
                const auto& area = areas[i];
                assert(area.left >= Margin && area.right <= width - Margin && area.right > area.left);
                assert(area.top >= header.date.bottom && area.bottom <= header.gridTop);
                assert(!overlap(area, header.period));
                for (size_t j = i + 1; j < areas.size(); ++j) assert(!overlap(area, areas[j]));
            }
            assert(header.weather.top == header.date.top && header.date.top == header.clock.top);
            if (FamilyOf(theme) == VisualFamily::Google) {
                assert(toolbar.previous.bottom < toolbar.Tab(0).top);
                assert(toolbar.Tab(4).right < toolbar.refresh.left);
            } else if (FamilyOf(theme) == VisualFamily::Apple) {
                assert(toolbar.Tab(4).bottom < header.period.top);
                assert(toolbar.previous.top >= header.period.top && toolbar.previous.bottom <= header.period.bottom);
                assert(toolbar.Tab(4).right < toolbar.refresh.left);
            }
        }
    }
    WNDCLASSW cls{};
    cls.lpfnWndProc = WindowProc; cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"CalendarDesktop.FamilyLayoutTests";
    assert(RegisterClassW(&cls));
    const auto selected = sys_days(year{2026}/November/9);
    Feed feed{L"demo:layout", {}};
    for (int index = 0; index < 16; ++index)
        feed.events.push_back({selected, selected + days{1}, 540 + index * 30, L"Layout event " + std::to_wstring(index)});
    feeds = {feed};
    for (int family = 0; family < int(Theme::Count); ++family) for (int width : {300, 390}) {
        View view{};
        view.config = {100, width, 520, 15, Mode::Compact, RGB(23,29,41), RGB(238,244,255), RGB(130,217,205),
            {{L"Layout", L"demo:layout", RGB(130,217,205)}}, L"", L"", RGB(255,117,117), true, true, true};
        view.config.theme = Theme(family);
        if (width == 300) {
            view.config.clockSize = 48; view.config.dateSize = 28; view.config.weather.size = 28;
        }
        view.width = width; view.height = std::min(PanelHeight(view.config, width), width == 300 ? 540 : 800);
        view.dpi = width == 300 ? 192 : 144;
        view.Select(selected);
        HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, cls.lpszClassName, L"", WS_POPUP,
            0, 0, view.Scale(width), view.Scale(view.height), nullptr, nullptr, cls.hInstance, &view);
        assert(window);
        const auto header = LayoutHeader(view.config, width);
        const auto toolbar = LayoutToolbar(width, header, view.config.theme);
        const auto click = [&](const RECT& area) {
            const int x = view.Scale((area.left + area.right) / 2), y = view.Scale((area.top + area.bottom) / 2);
            WindowProc(window, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
        };
        const auto hit = [&](const RECT& area) {
            POINT point{view.Scale((area.left + area.right) / 2), view.Scale((area.top + area.bottom) / 2)};
            ClientToScreen(window, &point);
            return WindowProc(window, WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y));
        };
        for (const auto& area : {toolbar.previous, toolbar.today, toolbar.next, toolbar.refresh, toolbar.lock}) assert(hit(area) == HTCLIENT);
        assert(hit(header.period) == HTCAPTION);
        click(toolbar.next); assert(view.month == year{2026}/December);
        click(toolbar.previous); assert(view.month == year{2026}/November);
        click(toolbar.today); assert(view.selected == Today());
        view.Select(selected);
        for (int mode = 0; mode < 5; ++mode) {
            const auto tab = toolbar.Tab(mode);
            assert(hit(tab) == HTCLIENT);
            click(tab); assert(view.mode == Mode(mode));
            view.height = std::min(PanelHeight(view.config, width, view.mode), width == 300 ? 540 : 800);
            SetWindowPos(window, nullptr, 0, 0, view.Scale(width), view.Scale(view.height), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            InvalidateRect(window, nullptr, FALSE); Paint(window, view);
            for (const auto& target : view.dayTargets) {
                assert(target.area.left >= Margin && target.area.right <= width - Margin);
                assert(target.area.top >= header.gridTop && target.area.bottom <= view.height - Margin);
                assert(target.area.right > target.area.left && target.area.bottom > target.area.top);
            }
            if (mode == int(Mode::Day)) assert(view.dayTargets.empty());
            else assert(std::ranges::any_of(view.dayTargets, [&](const auto& target) { return target.day == selected; }));
            if (view.agendaCount > view.agendaPage && view.agendaPage) {
                const int before = view.agendaOffset;
                click(view.agendaNext); assert(view.agendaOffset == before + 1);
                click(view.agendaPrevious); assert(view.agendaOffset == before);
            }
        }
        click(toolbar.lock); assert(view.interactionLocked);
        const auto before = view.selected;
        click(toolbar.next); click(toolbar.Tab(0)); assert(view.selected == before && view.mode == Mode::Year);
        click(toolbar.lock); assert(!view.interactionLocked);
        const auto target = *std::ranges::find_if(view.dayTargets, [&](const auto& day) { return day.day == selected; });
        click(target.area); assert(view.mode == Mode::Month && view.selected == selected);
        DestroyWindow(window);
    }
    feeds.clear();
    assert(UnregisterClassW(cls.lpszClassName, cls.hInstance));
    std::cout << "PASS: distinct family geometry, non-overlapping controls, DPI hit-testing, all views, pagination, navigation and lock\n";
}

void TestWeather() {
    assert(Coordinate(L" 40.4168 ", 90) == L"40.417");
    assert(Coordinate(L"-3.7038", 180) == L"-3.704");
    assert(Coordinate(L"+90", 90) == L"90.000");
    assert(Coordinate(L"-0.0001", 90) == L"0.000");
    for (auto value : {L"", L" ", L"91", L"-90.01", L"40,4", L"nan", L"inf", L"1e1", L"1&x=1", L"1.2.3", L"+", L"--1"})
        assert(Coordinate(value, 90).empty());
    WeatherSettings config;
    assert(!WeatherConfigured(config) && WeatherUrl(config).empty());
    config.latitude = L"40.417";
    assert(!WeatherConfigured(config));
    config.longitude = L"-3.704";
    config.place = L"Private local label";
    auto url = WeatherUrl(config);
    assert(url.starts_with(L"https://api.open-meteo.com/v1/forecast?latitude=40.417&longitude=-3.704&"));
    assert(url.find(L"Private") == url.npos && url.find(L"timezone=auto") != url.npos);
    const auto metricKey = WeatherKey(config);
    config.imperial = true;
    assert(WeatherKey(config) != metricKey);
    assert(WeatherUrl(config).ends_with(L"temperature_unit=fahrenheit&wind_speed_unit=mph"));
    config.enabled = false;
    assert(WeatherUrl(config).empty());
    config.enabled = true; config.imperial = false;

    const std::string body = R"({"current_units":{"temperature_2m":"°C","weather_code":"wmo code"},
        "current":{"temperature_2m":18.4,"weather_code":2,"is_day":1,"apparent_temperature":17.1,
        "relative_humidity_2m":58,"wind_speed_10m":12.5},
        "daily":{"temperature_2m_max":[21.2],"temperature_2m_min":[10.3]},"unused":{"escaped":"a\\\"b"}})";
    WeatherReading reading;
    assert(ParseWeather(body, reading));
    assert(reading.valid && reading.details && reading.daily && reading.day);
    assert(reading.temperature == 18.4 && reading.high == 21.2 && reading.low == 10.3 && reading.code == 2);
    assert(Temperature(reading.temperature, config) == L"18 °C");
    config.imperial = true;
    assert(Temperature(-7.6, config) == L"-8 °F");
    config.imperial = false;
    assert(!WeatherStale(reading, config));
    reading.fetched = system_clock::now() - 31min;
    assert(WeatherStale(reading, config));
    config.interval = 60;
    assert(!WeatherStale(reading, config));
    reading.fetched = system_clock::now() - 121min;
    assert(WeatherStale(reading, config));
    reading.fetched = system_clock::now() + 1min;
    assert(WeatherStale(reading, config));

    for (auto bad : {"{}", "null", "[]", "{\"current_units\":{\"temperature_2m\":18,\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":null,\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":\"18\",\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":true,\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":18,\"weather_code\":2.5,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":18,\"weather_code\":999,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":18,\"weather_code\":0,\"is_day\":2}}",
        "{\"current\":{\"temperature_2m\":1e9999,\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":018,\"weather_code\":0,\"is_day\":1}}",
        "{\"current\":{\"temperature_2m\":18,\"temperature_2m\":19,\"weather_code\":0,\"is_day\":1}}"}) {
        WeatherReading untouched; untouched.temperature = 123;
        assert(!ParseWeather(bad, untouched) && !untouched.valid && untouched.temperature == 123);
    }
    assert(!ParseWeather(body + "garbage", reading));
    assert(!ParseWeather(std::string(65537, ' '), reading));
    assert(ParseWeather(R"({"current":{"temperature_2m":-2,"weather_code":0,"is_day":0},
        "daily":{"temperature_2m_max":[null],"temperature_2m_min":[null]}})", reading));
    assert(reading.valid && !reading.day && !reading.details && !reading.daily);
    assert(std::wstring(WeatherIcon(reading)) == L"☾");

    pending.weather = config;
    assert(PublishWeather(WeatherKey(config), reading, true));
    assert(WeatherFor(config).valid && WeatherFor(config).temperature == -2);
    const auto fetched = WeatherFor(config).fetched;
    assert(PublishWeather(WeatherKey(config), {}, false));
    assert(WeatherFor(config).failed && WeatherFor(config).valid && WeatherFor(config).fetched == fetched);
    auto changed = config; changed.imperial = true;
    assert(!WeatherFor(changed).valid);
    pending.weather = changed;
    assert(!PublishWeather(WeatherKey(config), reading, true));
    assert(PublishWeather(WeatherKey(changed), {}, false));
    assert(!WeatherFor(changed).valid && WeatherFor(changed).failed);
    changed.enabled = false;
    assert(!WeatherFor(changed).valid && WeatherKey(changed).empty());
    weatherReading = {};
    pending = {};
    std::cout << "PASS: weather coordinates, disabled network, units, scoped JSON, malformed/null data, stale readings and obsolete-result rejection\n";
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
            SelectObject(dc, width < 420 ? tiny : small);
            SIZE todaySize{}, lockSize{};
            const auto todayText = UiText(L"Today", L"Hoy");
            const auto lockText = width < 420 ? UiText(L"Lock", L"Bloq.") : UiText(L"Lock", L"Bloqueo");
            assert(GetTextExtentPoint32W(dc, todayText, int(std::wcslen(todayText)), &todaySize));
            assert(GetTextExtentPoint32W(dc, lockText, int(std::wcslen(lockText)), &lockSize));
            assert(todaySize.cx <= MulDiv(layout.today.right - layout.today.left, dpi, 96));
            assert(lockSize.cx <= MulDiv(layout.lock.right - layout.lock.left - 16, dpi, 96));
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
    const auto layout = LayoutToolbar(view.width, LayoutHeader(view.config, view.width).toolbarTop);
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
    POINT title{100, LayoutHeader(view.config, view.width).period.top + 2}; ClientToScreen(window, &title);
    const auto titlePoint = MAKELPARAM(title.x, title.y);
    assert(WindowProc(window, WM_NCHITTEST, 0, titlePoint) == HTCLIENT);
    click(layout.lock); assert(!view.interactionLocked);
    assert(WindowProc(window, WM_NCHITTEST, 0, titlePoint) == HTCAPTION);
    const auto weatherArea = LayoutHeader(view.config, view.width).weather;
    POINT weatherPoint{weatherArea.left + 5, weatherArea.top + 5};
    const auto weatherMouse = MAKELPARAM(weatherPoint.x, weatherPoint.y);
    WindowProc(window, WM_MOUSEMOVE, 0, weatherMouse);
    assert(view.weatherHovered);
    ClientToScreen(window, &weatherPoint);
    assert(WindowProc(window, WM_NCHITTEST, 0, MAKELPARAM(weatherPoint.x, weatherPoint.y)) == HTCLIENT);
    WindowProc(window, WM_MOUSELEAVE, 0, 0);
    assert(!view.weatherHovered);
    weatherWakeEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    assert(weatherWakeEvent);
    click(weatherArea);
    assert(WaitForSingleObject(weatherWakeEvent, 0) == WAIT_OBJECT_0);
    click(layout.lock);
    click(weatherArea);
    assert(WaitForSingleObject(weatherWakeEvent, 0) == WAIT_TIMEOUT);
    click(layout.lock);
    assert(CloseHandle(weatherWakeEvent));
    weatherWakeEvent = nullptr;
    click(layout.next); assert(view.month == year{2026}/November);
    click(layout.Tab(4)); assert(view.mode == Mode::Year);
    wheel(); assert(view.month == year{2025}/November);
    DestroyWindow(window);
    assert(UnregisterClassW(testClass, module));
    std::cout << "PASS: toolbar bounds and labels, lock/unlock, wheel, clicks and dragging\n";
}

void TestCompactIndicators() {
    assert(CompactRowHeight(454) > 27);
    Settings config{};
    config.showClock = true;
    config.height = 390;
    assert(CompactRowHeight(PanelHeight(config, 390)) >= 27);
    assert(CompactRowHeight(1100) == 36);
    for (int width : {300, 390, 500, 1200}) for (int requestedHeight : {390, 454, 750, 1100}) {
        config.height = requestedHeight;
        const int height = PanelHeight(config, width);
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
    config.height = 454;
    const auto multipleRows = LayoutCompactIndicators((390 - 2 * Margin) / 7, CompactRowHeight(PanelHeight(config, 390)), 10);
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

void TestThemes() {
    testStringSettings = {{L"background", L"#171D29"}, {L"text", L"#EEF4FF"},
        {L"accent", L"#01F7F7"}, {L"holidays.color", L"#DE0D05"},
        {L"initialView", L"month"}, {L"opacityMode", L"background"},
        {L"sources[0].name", L"Demo"}, {L"sources[0].url", L"demo:work"},
        {L"sources[0].color", L"#BEA5FF"},
        {L"dateFormat", L"dddd, d 'de' MMMM"}, {L"weather.color", L"#DDEEFF"},
        {L"clockColor", L"#128041"}, {L"dateColor", L"#A030D0"},
        {L"weekStart", L"wednesday"},
        {L"weather.latitude", L"40.4168"}, {L"weather.longitude", L"-3.7038"},
        {L"weather.placeName", L"Local label"}, {L"weather.units", L"imperial"}};
    testIntSettings = {{L"opacity", 0}, {L"width", 650}, {L"height", 620},
        {L"refresh", 15}, {L"showClock", 1}, {L"holidays.markSundays", 1},
        {L"clockSize", 37}, {L"dateSize", 23}, {L"weather.fontSize", 22},
        {L"weather.enabled", 1}, {L"weather.updateMinutes", 20}};
    LoadSettings();
    const auto saved = pending;
    assert(saved.weekStart == 2);
    const auto original = PaletteFor(saved);
    assert(saved.theme == Theme::Original);
    assert(original.background == RGB(23, 29, 41) && original.text == RGB(238, 244, 255));
    assert(original.accent == RGB(1, 247, 247) && original.holiday == RGB(222, 13, 5));
    testStringSettings[L"theme"] = L"unknown-future-theme";
    LoadSettings();
    assert(pending.theme == Theme::Original);

    constexpr PCWSTR testClass = L"CalendarDesktop.ThemeTests";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = testClass;
    assert(RegisterClassW(&windowClass));
    View view{};
    view.config = saved;
    view.mode = Mode::Week;
    view.Select(sys_days(year{2026}/November/17));
    view.interactionLocked = true;
    view.agendaOffset = 3;
    const auto selected = view.selected;
    HWND window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        testClass, L"", WS_POPUP, 0, 0, 650, 620, nullptr, nullptr, windowClass.hInstance, &view);
    assert(window);
    const auto& names = ThemeKeys;
    std::set<COLORREF> accentColors;
    for (int index = 0; index < int(Theme::Count); ++index) {
        testStringSettings[L"theme"] = names[index];
        LoadSettings();
        assert(pending.theme == Theme(index));
        WindowProc(window, SettingsMessage, 0, 0);
        assert(!IsWindowVisible(window));
        assert(view.config.theme == Theme(index));
        assert(view.mode == Mode::Week && view.selected == selected && view.agendaOffset == 3);
        assert(view.interactionLocked);
        const auto& config = view.config;
        assert(config.background == saved.background && config.text == saved.text && config.accent == saved.accent);
        assert(config.holidayColor == saved.holidayColor && config.opacity == 0 && config.transparentBackground);
        assert(config.width == 650 && config.height == 620 && config.showClock && config.markSundays);
        assert(config.clockSize == 37 && config.dateSize == 23 && config.dateFormat == L"dddd, d 'de' MMMM");
        assert(config.clockColor == L"#128041" && config.dateColor == L"#A030D0");
        assert(config.weather.size == 22 && config.weather.color == L"#DDEEFF" && config.weather.interval == 20);
        assert(config.weather.enabled && config.weather.imperial && config.weather.place == L"Local label");
        assert(config.weather.latitude == L"40.417" && config.weather.longitude == L"-3.704");
        assert(config.sources.size() == 1 && config.sources[0].url == L"demo:work" &&
               config.sources[0].color == RGB(190, 165, 255));
        const auto palette = PaletteFor(config);
        const auto clockColor = HeaderColor(config.clockColor, palette.accent, palette.background);
        const auto dateColor = HeaderColor(config.dateColor, palette.text, palette.background);
        assert(ContrastRatio(clockColor, palette.background) >= 4.5);
        assert(ContrastRatio(dateColor, palette.background) >= 4.5);
        assert(HeaderColor(L"auto", palette.accent, palette.background) == ReadableColor(palette.accent, palette.background));
        assert(HeaderColor(L"auto", palette.text, palette.background) == ReadableColor(palette.text, palette.background));
        assert(HeaderColor(L"invalid", palette.text, palette.background) == HeaderColor(L"auto", palette.text, palette.background));
        accentColors.insert(palette.accent);
        if (index != 0) {
            assert(ContrastRatio(palette.text, palette.background) >= 4.5);
            assert(ContrastRatio(palette.accent, palette.background) >= 4.5);
            assert(ContrastRatio(palette.muted, palette.background) >= 4.5);
            assert(ContrastRatio(palette.holiday, palette.background) >= 4.5);
            for (COLORREF color : {RGB(255, 255, 255), RGB(0, 0, 0), RGB(130, 217, 205), RGB(222, 13, 5)}) {
                assert(ContrastRatio(ReadableColor(color, palette.background), palette.background) >= 4.5);
                assert(ContrastRatio(ContrastText(color), color) >= 4.5);
            }
        }
    }
    assert(accentColors.size() >= 10);
    testStringSettings[L"theme"] = L"original";
    LoadSettings();
    WindowProc(window, SettingsMessage, 0, 0);
    const auto restored = PaletteFor(view.config);
    assert(restored.background == original.background && restored.text == original.text && restored.accent == original.accent);
    assert(restored.muted == original.muted && restored.holiday == original.holiday);
    assert(DestroyWindow(window));
    assert(UnregisterClassW(testClass, windowClass.hInstance));
    testStringSettings.clear();
    testIntSettings.clear();
    std::cout << "PASS: twelve saved themes, legacy fallback, contrast, live changes and custom-setting preservation\n";
}
}

DWORD WINAPI ToolLifecycleWatchdog(void* event) {
    if (WaitForSingleObject(static_cast<HANDLE>(event), 15000) != WAIT_OBJECT_0) {
        std::fputs("Tool lifecycle did not finish within 15 seconds\n", stderr);
        ExitProcess(1);
    }
    return 0;
}

void TestToolLifecycle() {
    HANDLE completed = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    assert(completed);
    HANDLE watchdog = CreateThread(nullptr, 0, ToolLifecycleWatchdog, completed, 0, nullptr);
    assert(watchdog);
    for (int attempt = 0; attempt < 2; ++attempt) {
        assert(WhTool_ModInit());
        assert(widget && uiThread && fetchThread && weatherThread && weatherWakeEvent);
        assert(WaitForSingleObject(readyEvent, 0) == WAIT_OBJECT_0);
        WhTool_ModSettingsChanged();
        WhTool_ModUninit();
        assert(!widget && !uiThread && !fetchThread && !stopEvent && !wakeEvent && !readyEvent);
        assert(!weatherThread && !weatherWakeEvent && !weatherReading.valid);
        assert(feeds.empty());
        WNDCLASSW windowClass{};
        assert(!GetClassInfoW(GetModuleHandleW(nullptr), WindowClass, &windowClass));
    }
    assert(SetEvent(completed));
    assert(WaitForSingleObject(watchdog, INFINITE) == WAIT_OBJECT_0);
    assert(CloseHandle(watchdog) && CloseHandle(completed));
    std::cout << "PASS: tool initialization, settings callbacks, thread joins and window-class cleanup\n";
}

#include "calendar-improvements.h"

int main() {
    std::cout << std::unitbuf;
    TestExpandedRecurrences();
    TestCalendarPreferences();
    TestSavedPosition();
    TestExceptions();
    TestTimeZonesAndCancellation();
    TestLocalization();
    TestHeader();
    TestFamilyLayouts();
    TestWeather();
    TestOverflow();
    TestToolbarAndLock();
    TestCompactIndicators();
    TestMadridHolidays();
    TestRefreshAnimation();
    TestThemes();
    TestToolLifecycle();
}
