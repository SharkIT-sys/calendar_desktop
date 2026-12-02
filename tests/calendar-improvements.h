// Regression cases for RFC 5545 date filters, preferences and stored position.
namespace {
struct FixedCalendarClock {
    bool previous = fixedClock;
    SYSTEMTIME saved = fixedLocal;
    FixedCalendarClock() { fixedClock = true; fixedLocal = {2026, 11, 1, 9, 10, 24, 0, 0}; }
    ~FixedCalendarClock() { fixedClock = previous; fixedLocal = saved; }
};

void TestExpandedRecurrences() {
    FixedCalendarClock clock;
    const auto check = [](const char* start, const char* rule, std::initializer_list<const char*> expected) {
        const auto feed = Import(Entry(std::string("UID:filtered\r\nDTSTART:") + start +
            "T090000\r\nRRULE:" + rule + "\r\nSUMMARY:Filtered\r\n"));
        if (feed.events.size() != expected.size()) {
            std::cerr << "Recurrence count: " << rule << ": " << feed.events.size() << " != " << expected.size() << '\n';
            std::abort();
        }
        for (auto date : expected) Has(feed, ParseDate(date).day, 540, L"Filtered");
    };
    check("20261103", "FREQ=WEEKLY;COUNT=6;BYDAY=TU,TH;WKST=MO",
        {"20261103", "20261105", "20261110", "20261112", "20261117", "20261119"});
    check("20261103", "FREQ=WEEKLY;INTERVAL=2;COUNT=5;BYDAY=TU,SU;WKST=SU",
        {"20261103", "20261115", "20261117", "20261129", "20261201"});
    check("20261103", "FREQ=WEEKLY;INTERVAL=2;COUNT=5;BYDAY=TU,SU;WKST=MO",
        {"20261103", "20261108", "20261117", "20261122", "20261201"});
    check("20260112", "FREQ=MONTHLY;COUNT=4;BYDAY=2MO",
        {"20260112", "20260209", "20260309", "20260413"});
    check("20260130", "FREQ=MONTHLY;COUNT=4;BYDAY=-1FR",
        {"20260130", "20260227", "20260327", "20260424"});
    check("20260115", "FREQ=MONTHLY;COUNT=6;BYMONTHDAY=15,-1",
        {"20260115", "20260131", "20260215", "20260228", "20260315", "20260331"});
    check("20260131", "FREQ=MONTHLY;COUNT=4;BYMONTHDAY=31",
        {"20260131", "20260331", "20260531", "20260731"});
    check("20260130", "FREQ=MONTHLY;COUNT=4;BYDAY=MO,TU,WE,TH,FR;BYSETPOS=-1",
        {"20260130", "20260227", "20260331", "20260430"});
    check("20260112", "FREQ=MONTHLY;COUNT=3;BYDAY=MO;BYSETPOS=2,2",
        {"20260112", "20260209", "20260309"});
    check("20260105", "FREQ=MONTHLY;COUNT=6;BYDAY=MO,TU;BYMONTHDAY=1,2,3,4,5,6,7",
        {"20260105", "20260106", "20260202", "20260203", "20260302", "20260303"});
    check("20260130", "FREQ=DAILY;COUNT=5;BYDAY=MO,TU,WE,TH,FR",
        {"20260130", "20260202", "20260203", "20260204", "20260205"});
    check("20260308", "FREQ=YEARLY;BYMONTH=3,11;BYDAY=2SU;COUNT=4",
        {"20260308", "20261108", "20270314", "20271114"});
    check("20260101", "FREQ=YEARLY;BYMONTH=1,7;BYMONTHDAY=1;COUNT=4",
        {"20260101", "20260701", "20270101", "20270701"});
    check("20240229", "FREQ=YEARLY;COUNT=2", {"20240229", "20280229"});
    check("20240229", "FREQ=MONTHLY;BYMONTH=2;BYMONTHDAY=29;COUNT=2", {"20240229", "20280229"});
    check("20260105", "FREQ=YEARLY;BYDAY=1MO;COUNT=3", {"20260105", "20270104", "20280103"});
    check("20261103", "FREQ=WEEKLY;BYDAY=TU,TH;UNTIL=20261112T090000",
        {"20261103", "20261105", "20261110", "20261112"});
    check("20261103", "FREQ=WEEKLY;BYDAY=TU,TH;UNTIL=20261112T085959",
        {"20261103", "20261105", "20261110"});
    {
        // The nonexistent 02:30 at the US spring transition must not consume COUNT.
        const auto feed = Import(Entry("DTSTART;TZID=America/New_York:20260307T023000\r\n"
            "RRULE:FREQ=DAILY;COUNT=3\r\nSUMMARY:Spring gap\r\n"));
        assert(feed.events.size() == 3);
        for (auto raw : {"20260307T023000", "20260309T023000", "20260310T023000"}) {
            const auto expected = ParseDate(raw, "America/New_York");
            Has(feed, expected.day, expected.minute, L"Spring gap");
        }
        // A gap before the display window must still not consume COUNT.
        const auto historical = Import(Entry("DTSTART;TZID=America/New_York:20250101T023000\r\n"
            "RRULE:FREQ=DAILY;COUNT=367\r\nSUMMARY:Historical gap\r\n"));
        const auto last = ParseDate("20260103T023000", "America/New_York");
        Has(historical, last.day, last.minute, L"Historical gap");
        assert(std::ranges::none_of(historical.events, [&](const Event& event) { return event.start > last.day; }));
    }
    for (const char* rule : {"FREQ=WEEKLY;BYDAY=1MO", "FREQ=WEEKLY;BYMONTHDAY=1",
            "FREQ=MONTHLY;BYDAY=0MO", "FREQ=MONTHLY;BYMONTHDAY=0", "FREQ=YEARLY;BYMONTH=13",
            "FREQ=DAILY;WKST=XX", "FREQ=DAILY;BYSETPOS=1", "FREQ=DAILY;BYHOUR=10",
            "FREQ=DAILY;COUNT=2;COUNT=3", "FREQ=WEEKLY;BYDAY=MO,", "FREQ=MONTHLY;BYSETPOS=0;BYDAY=MO"}) {
        const auto feed = Import(Entry(std::string("DTSTART:20261103\r\nRRULE:") + rule + "\r\n"), UnsupportedRule);
        assert(feed.events.size() == 1);
    }
    {
        const auto master = Entry("UID:filters\r\nDTSTART:20261103T090000\r\nRRULE:FREQ=WEEKLY;BYDAY=TU,TH;COUNT=4\r\n"
            "EXDATE:20261105T090000\r\nRDATE:20261107T090000\r\nSUMMARY:Base\r\n");
        const auto move = Entry("UID:filters\r\nRECURRENCE-ID:20261110T090000\r\nDTSTART:20261111T100000\r\nSUMMARY:Moved\r\n");
        const auto cancel = Entry("UID:filters\r\nRECURRENCE-ID:20261112T090000\r\nSTATUS:CANCELLED\r\n");
        const auto feed = Import(move + cancel + master);
        assert(feed.events.size() == 3);
        Has(feed, ParseDate("20261103").day, 540, L"Base");
        Has(feed, ParseDate("20261107").day, 540, L"Base");
        Has(feed, ParseDate("20261111").day, 600, L"Moved");
        const auto future = Entry("UID:filters\r\nRECURRENCE-ID;RANGE=THISANDFUTURE:20261105T090000\r\n"
            "DTSTART:20261106T100000\r\nSUMMARY:Future\r\n");
        const auto changed = Import(master + future);
        Has(changed, ParseDate("20261106").day, 600, L"Future");
        Has(changed, ParseDate("20261111").day, 600, L"Future");
        Has(changed, ParseDate("20261113").day, 600, L"Future");
    }
    {
        const auto ancient = Import(Entry("DTSTART:16010101\r\nRRULE:FREQ=DAILY;BYDAY=MO\r\n"));
        assert(ancient.events.size() > 150 && ancient.events.size() < 165);
        for (size_t index = 1; index < ancient.events.size(); ++index)
            assert(WeekdayIndex(ancient.events[index].start) == 0);
    }
    std::cout << "PASS: weekly/monthly/yearly filters, ordinals, WKST, BYSETPOS, COUNT/UNTIL, invalid dates and recurrence exceptions\n";
}

void TestCalendarPreferences() {
    const auto selected = sys_days(year{2026}/November/9);
    for (PCWSTR locale : {L"en-US", L"es-ES", L"ja-JP"}) {
        View view;
        view.selected = selected; view.month = year{2026}/November;
        for (int first = 0; first < 7; ++first) {
            view.config.weekStart = first;
            assert(WeekdayIndex(WeekBeginning(selected, FirstWeekday(view.config, locale))) == first);
        }
        view.config.weekStart = -1;
        DWORD expected = 0;
        assert(GetLocaleInfoEx(locale, LOCALE_IFIRSTDAYOFWEEK | LOCALE_RETURN_NUMBER,
            reinterpret_cast<PWSTR>(&expected), sizeof(expected)/sizeof(wchar_t)));
        assert(FirstWeekday(view.config, locale) == int(expected));
        SYSTEMTIME date{2026, 11, 0, 1}; wchar_t buffer[256]{};
        assert(GetDateFormatEx(locale, DATE_YEARMONTH, &date, nullptr, buffer, 256, nullptr));
        assert(PeriodCaption(view, locale) == buffer);
        view.mode = Mode::Day; date.wDay = 9;
        assert(GetDateFormatEx(locale, DATE_LONGDATE, &date, nullptr, buffer, 256, nullptr));
        assert(PeriodCaption(view, locale) == buffer);
        view.mode = Mode::Week; view.config.weekStart = 0;
        wchar_t pattern[128]{}, last[256]{};
        assert(GetLocaleInfoEx(locale, LOCALE_SMONTHDAY, pattern, 128));
        assert(GetDateFormatEx(locale, 0, &date, pattern, buffer, 256, nullptr));
        date.wDay = 15;
        assert(GetDateFormatEx(locale, 0, &date, pattern, last, 256, nullptr));
        assert(PeriodCaption(view, locale) == std::wstring(buffer) + L" – " + last);
        view.selected = sys_days(year{2026}/December/31);
        date = {2026, 12, 0, 28};
        assert(GetDateFormatEx(locale, DATE_SHORTDATE, &date, nullptr, buffer, 256, nullptr));
        date = {2027, 1, 0, 3};
        assert(GetDateFormatEx(locale, DATE_SHORTDATE, &date, nullptr, last, 256, nullptr));
        assert(PeriodCaption(view, locale) == std::wstring(buffer) + L" – " + last);
    }
    assert(ParseWeekStart(L"sunday") == 6 && ParseWeekStart(L"wednesday") == 2);
    assert(ParseWeekStart(L"locale") == -1 && ParseWeekStart(L"unknown") == -1);
    Settings config{};
    for (int percent : {0, 1, 9, 10, 50, 100}) {
        config.opacity = percent; config.transparentBackground = false;
        assert(EffectiveOpacity(config) == (std::max(10, percent)*255+50)/100);
        config.transparentBackground = true;
        assert(EffectiveOpacity(config) == (percent*255+50)/100);
    }
    WNDCLASSW cls{}; cls.hInstance=GetModuleHandleW(nullptr); cls.lpfnWndProc=WindowProc;
    cls.lpszClassName=L"CalendarDesktop.WeekStartTests"; assert(RegisterClassW(&cls));
    for (int family = 0; family < int(Theme::Count); ++family) {
        View view; view.config.opacity=100; view.config.width=390; view.config.height=600;
        view.config.theme=Theme(family); view.width=390; view.height=700; view.Select(selected);
        HWND window=CreateWindowExW(WS_EX_LAYERED,cls.lpszClassName,L"",WS_POPUP,0,0,390,700,nullptr,nullptr,cls.hInstance,&view);
        assert(window);
        for (int first = 0; first < 7; ++first) {
            view.config.weekStart=first;
            for (Mode mode : {Mode::Compact,Mode::Month,Mode::Week,Mode::Year}) {
                view.ChangeMode(mode); InvalidateRect(window,nullptr,FALSE); Paint(window,view);
                assert(!view.dayTargets.empty());
                if(mode==Mode::Week) assert(view.dayTargets.front().day==WeekBeginning(selected,first));
                if(mode==Mode::Compact) assert(view.dayTargets.front().day==WeekBeginning(sys_days(view.month/1),first));
                const auto found=std::ranges::find(view.dayTargets,selected,&View::DayTarget::day);
                assert(found!=view.dayTargets.end());
            }
        }
        assert(DestroyWindow(window));
    }
    assert(UnregisterClassW(cls.lpszClassName,cls.hInstance));
    std::cout << "PASS: Windows regional period titles, seven week starts in all themes/views and visible zero-opacity floor\n";
}

void TestSavedPosition() {
    testStoredValues.clear();
    const auto negative=ClampPanel({-1920,0,0,1080},{-1800,120},390,520);
    assert(negative.left==-1800 && negative.top==120);
    const auto removed=ClampPanel({0,0,1280,720},{-3000,4000},390,520);
    assert(removed.left==0 && removed.top==200);
    WNDCLASSW cls{}; cls.hInstance=GetModuleHandleW(nullptr); cls.lpfnWndProc=WindowProc;
    cls.lpszClassName=L"CalendarDesktop.PositionTests"; assert(RegisterClassW(&cls));
    View first; first.positioned=true;
    HWND window=CreateWindowExW(0,cls.lpszClassName,L"",WS_POPUP,120,160,390,520,nullptr,nullptr,cls.hInstance,&first);
    assert(window); WindowProc(window,WM_EXITSIZEMOVE,0,0);
    RECT saved{}; assert(GetWindowRect(window,&saved));
    assert(testStoredValues[L"positionSaved"]==1 && testStoredValues[L"positionX"]==saved.left && testStoredValues[L"positionY"]==saved.top);
    assert(DestroyWindow(window));
    View restored; restored.config.width=390; restored.config.height=520;
    window=CreateWindowExW(0,cls.lpszClassName,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,cls.hInstance,&restored);
    assert(window); ApplyAppearance(window,restored);
    RECT actual{}; assert(GetWindowRect(window,&actual));
    MONITORINFO info{sizeof(info)}; assert(GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info));
    const auto expected=ClampPanel(info.rcWork,{saved.left,saved.top},actual.right-actual.left,actual.bottom-actual.top);
    assert(actual.left==expected.left && actual.top==expected.top);
    assert(DestroyWindow(window)); assert(UnregisterClassW(cls.lpszClassName,cls.hInstance));
    testStoredValues.clear();
    std::cout << "PASS: drag position persistence, restart restoration, negative coordinates and missing-monitor clamping\n";
}
}
