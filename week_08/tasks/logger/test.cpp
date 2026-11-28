#include <gtest/gtest.h>

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "logger.cpp"


namespace {

using TimePoint = std::chrono::system_clock::time_point;

class RecordingLogger : public Logger {
public:
    const std::vector<std::string>& Received() const {
        return received_;
    }
private:
    std::vector<std::string> received_;
    void Write(const std::string& line) override {
        received_.push_back(line);
    }
};

class LoggerFixture : public ::testing::Test {
protected:
    const std::string FIXED_STAMP = "2026-11-26 12:00:00.123";

    static TimePoint At(std::chrono::seconds seconds, std::chrono::milliseconds ms = std::chrono::milliseconds(0)) {
        return TimePoint(seconds + ms);
    }

    static constexpr std::time_t FIXED_SECONDS = 1795694400;

    const Logger::Clock FIXED_NOON = [] { return At(std::chrono::seconds(FIXED_SECONDS), std::chrono::milliseconds(123)); };
    const Logger::Clock FIXED_FIVE_MS = [] { return At(std::chrono::seconds(FIXED_SECONDS), std::chrono::milliseconds(5)); };
    const Logger::Clock EPOCH_TIME = [] { return At(std::chrono::seconds(0)); };

    static TimePoint ParseStamp(const std::string& line) {
        std::tm tm = {};
        std::istringstream iss(line.substr(0, 19));
        iss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
        std::time_t t = timegm(&tm);
        int ms = std::stoi(line.substr(20, 3));
        return std::chrono::system_clock::from_time_t(t) + std::chrono::milliseconds(ms);
    }
};

}  // namespace

TEST_F(LoggerFixture, LoggerInterface_BaseIsAbstract) {
    EXPECT_TRUE(std::is_abstract_v<Logger>);
}

TEST_F(LoggerFixture, LoggerInterface_BaseHasVirtualDestructor) {
    EXPECT_TRUE(std::has_virtual_destructor_v<Logger>);
}

TEST_F(LoggerFixture, Format_LineIsStampLevelAndMessage) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "hello");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: hello");
}

TEST_F(LoggerFixture, Format_MillisecondsAreZeroPadded) {
    MemoryLogger log;
    log.SetClock(FIXED_FIVE_MS);
    log.Log(Level::INFO, "x");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], "2026-11-26 12:00:00.005 [INFO]: x");
}

TEST_F(LoggerFixture, Format_TimeIsUtcNotLocal) {
    MemoryLogger log;
    log.SetClock(EPOCH_TIME);
    log.Log(Level::INFO, "x");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], "1970-01-01 00:00:00.000 [INFO]: x");
}

TEST_F(LoggerFixture, Clock_SetClockChangesStamp) {
    MemoryLogger log;
    log.SetClock(EPOCH_TIME);
    log.Log(Level::INFO, "a");
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "b");
    ASSERT_EQ(log.Lines().size(), 2u);
    EXPECT_EQ(log.Lines()[0], "1970-01-01 00:00:00.000 [INFO]: a");
    EXPECT_EQ(log.Lines()[1], FIXED_STAMP + " [INFO]: b");
}

TEST_F(LoggerFixture, Clock_DefaultClockIsRealTime) {
    MemoryLogger log;
    auto before = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    log.Log(Level::INFO, "now");
    auto after = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    ASSERT_EQ(log.Lines().size(), 1u);
    TimePoint stamp = ParseStamp(log.Lines()[0]);
    EXPECT_LE(before, stamp);
    EXPECT_LE(stamp, after);
}

TEST_F(LoggerFixture, Clock_AllLevelsStampedWithinRealTime) {
    MemoryLogger log;
    auto before = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    log.Debug("d");
    log.Info("i");
    log.Warning("w");
    log.Error("e");
    log.Fatal("f");
    auto after = std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    ASSERT_EQ(log.Lines().size(), 5u);
    TimePoint prev = before;
    for (const auto& line : log.Lines()) {
        TimePoint stamp = ParseStamp(line);
        EXPECT_LE(before, stamp);
        EXPECT_LE(prev, stamp);
        EXPECT_LE(stamp, after);
        prev = stamp;
    }
}

TEST_F(LoggerFixture, LevelNames_AllNamesAppearInOutput) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::DEBUG, "a");
    log.Log(Level::INFO, "b");
    log.Log(Level::WARNING, "c");
    log.Log(Level::ERROR, "d");
    const auto& lines = log.Lines();
    ASSERT_EQ(lines.size(), 4u);
    EXPECT_EQ(lines[0], FIXED_STAMP + " [DEBUG]: a");
    EXPECT_EQ(lines[1], FIXED_STAMP + " [INFO]: b");
    EXPECT_EQ(lines[2], FIXED_STAMP + " [WARNING]: c");
    EXPECT_EQ(lines[3], FIXED_STAMP + " [ERROR]: d");
}

TEST_F(LoggerFixture, LevelNames_FatalIsHighestAndNamed) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.SetLevel(Level::ERROR);
    log.Log(Level::FATAL, "dead");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [FATAL]: dead");
}

TEST_F(LoggerFixture, Filter_DefaultLevelIsDebug) {
    MemoryLogger log;
    log.Log(Level::DEBUG, "x");
    EXPECT_EQ(log.Lines().size(), 1u);
}

TEST_F(LoggerFixture, Filter_MessagesBelowLevelAreDropped) {
    MemoryLogger log;
    log.SetLevel(Level::WARNING);
    log.Log(Level::DEBUG, "d");
    log.Log(Level::INFO, "i");
    EXPECT_TRUE(log.Lines().empty());
}

TEST_F(LoggerFixture, Filter_MessageAtLevelIsWritten) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.SetLevel(Level::WARNING);
    log.Log(Level::WARNING, "w");
    log.Log(Level::ERROR, "e");
    ASSERT_EQ(log.Lines().size(), 2u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [WARNING]: w");
    EXPECT_EQ(log.Lines()[1], FIXED_STAMP + " [ERROR]: e");
}

TEST_F(LoggerFixture, Filter_SetLevelAppliesToLaterCalls) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "before");
    log.SetLevel(Level::ERROR);
    log.Log(Level::INFO, "after");
    log.SetLevel(Level::DEBUG);
    log.Log(Level::INFO, "again");
    ASSERT_EQ(log.Lines().size(), 2u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: before");
    EXPECT_EQ(log.Lines()[1], FIXED_STAMP + " [INFO]: again");
}

TEST_F(LoggerFixture, Message_EmptyStringIsWrittenAsIs) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "");
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: ");
}

TEST_F(LoggerFixture, Message_WhitespaceIsPreserved) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "  a  b  ");
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]:   a  b  ");
}

TEST_F(LoggerFixture, Message_SpecialCharactersAreNotInterpreted) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "[ERROR]: fake");
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: [ERROR]: fake");
}

TEST_F(LoggerFixture, Message_NewlineInsideMessageIsKept) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "line1\nline2");
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: line1\nline2");
}

TEST_F(LoggerFixture, MemoryLogger_EmptyAtStart) {
    MemoryLogger log;
    EXPECT_TRUE(log.Lines().empty());
}

TEST_F(LoggerFixture, ConsoleLogger_WritesLinesWithNewline) {
    std::ostringstream out;
    ConsoleLogger console(out);
    console.SetClock(FIXED_NOON);
    console.Log(Level::WARNING, "low memory");
    console.Log(Level::ERROR, "boom");
    EXPECT_EQ(out.str(),
              FIXED_STAMP + " [WARNING]: low memory\n" +
              FIXED_STAMP + " [ERROR]: boom\n");
}

TEST_F(LoggerFixture, ConsoleLogger_RespectsFilter) {
    std::ostringstream out;
    ConsoleLogger console(out);
    console.SetClock(FIXED_NOON);
    console.SetLevel(Level::ERROR);
    console.Log(Level::WARNING, "hidden");
    console.Log(Level::ERROR, "shown");
    EXPECT_EQ(out.str(), FIXED_STAMP + " [ERROR]: shown\n");
}

TEST_F(LoggerFixture, ConsoleLogger_NothingWrittenWithoutMessages) {
    std::ostringstream out;
    ConsoleLogger console(out);
    EXPECT_TRUE(out.str().empty());
}

TEST_F(LoggerFixture, ConsoleLogger_WritesToStdoutWhenGivenCout) {
    testing::internal::CaptureStdout();
    ConsoleLogger console(std::cout);
    console.SetClock(FIXED_NOON);
    console.Info("out");
    EXPECT_EQ(testing::internal::GetCapturedStdout(), FIXED_STAMP + " [INFO]: out\n");
}

TEST_F(LoggerFixture, ConsoleLogger_WritesToStderrWhenGivenCerr) {
    testing::internal::CaptureStderr();
    ConsoleLogger console(std::cerr);
    console.SetClock(FIXED_NOON);
    console.Error("err");
    EXPECT_EQ(testing::internal::GetCapturedStderr(), FIXED_STAMP + " [ERROR]: err\n");
}

TEST_F(LoggerFixture, ConsoleLogger_StdoutAndStderrAreSeparate) {
    testing::internal::CaptureStdout();
    testing::internal::CaptureStderr();
    ConsoleLogger out(std::cout);
    ConsoleLogger err(std::cerr);
    out.SetClock(FIXED_NOON);
    err.SetClock(FIXED_NOON);
    out.Info("a");
    err.Warning("b");
    EXPECT_EQ(testing::internal::GetCapturedStdout(), FIXED_STAMP + " [INFO]: a\n");
    EXPECT_EQ(testing::internal::GetCapturedStderr(), FIXED_STAMP + " [WARNING]: b\n");
}

TEST_F(LoggerFixture, ConsoleLogger_EmptyMessageWrittenWithNewline) {
    std::ostringstream out;
    ConsoleLogger console(out);
    console.SetClock(FIXED_NOON);
    console.Info("");
    EXPECT_EQ(out.str(), FIXED_STAMP + " [INFO]: \n");
}

TEST_F(LoggerFixture, ConsoleLogger_ValuesAreJoinedBeforeWriting) {
    std::ostringstream out;
    ConsoleLogger console(out);
    console.SetClock(FIXED_NOON);
    console.Log(Level::INFO, "n=", 1, " ok");
    EXPECT_EQ(out.str(), FIXED_STAMP + " [INFO]: n=1 ok\n");
}

TEST_F(LoggerFixture, ConsoleLogger_LinesStayInCallOrder) {
    std::ostringstream out;
    ConsoleLogger console(out);
    console.SetClock(FIXED_NOON);
    console.Debug("1");
    console.Info("2");
    console.Warning("3");
    EXPECT_EQ(out.str(),
              FIXED_STAMP + " [DEBUG]: 1\n" +
              FIXED_STAMP + " [INFO]: 2\n" +
              FIXED_STAMP + " [WARNING]: 3\n");
}

TEST_F(LoggerFixture, CustomWrite_ReceivesFormattedLine) {
    RecordingLogger rec;
    Logger& base = rec;
    base.SetClock(FIXED_NOON);
    base.SetLevel(Level::INFO);
    base.Log(Level::DEBUG, "skip");
    base.Log(Level::INFO, "keep");
    ASSERT_EQ(rec.Received().size(), 1u);
    EXPECT_EQ(rec.Received()[0], FIXED_STAMP + " [INFO]: keep");
}

TEST_F(LoggerFixture, Join_SeveralValuesAreConcatenatedWithoutSeparator) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "x =", 3, "y =", 4.5);
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: x =3y =4.5");
}

TEST_F(LoggerFixture, Join_SingleValueHasNoSeparator) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "only");
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: only");
}

TEST_F(LoggerFixture, Join_NegativeIntegersAndZero) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, -7, 0);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: -70");
}

TEST_F(LoggerFixture, Helpers_EachHelperUsesItsLevel) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Debug("d");
    log.Info("i");
    log.Warning("w");
    log.Error("e");
    log.Fatal("f");
    ASSERT_EQ(log.Lines().size(), 5u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [DEBUG]: d");
    EXPECT_EQ(log.Lines()[1], FIXED_STAMP + " [INFO]: i");
    EXPECT_EQ(log.Lines()[2], FIXED_STAMP + " [WARNING]: w");
    EXPECT_EQ(log.Lines()[3], FIXED_STAMP + " [ERROR]: e");
    EXPECT_EQ(log.Lines()[4], FIXED_STAMP + " [FATAL]: f");
}

TEST_F(LoggerFixture, Helpers_RespectFilter) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.SetLevel(Level::WARNING);
    log.Debug("x");
    log.Info("y");
    log.Warning("w");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [WARNING]: w");
}

TEST_F(LoggerFixture, Helpers_AcceptSeveralValues) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Error("code", 500);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [ERROR]: code500");
}

TEST_F(LoggerFixture, Helpers_WorkThroughBaseReference) {
    RecordingLogger rec;
    Logger& base = rec;
    base.SetClock(FIXED_NOON);
    base.Warning("disk", 95, "%");
    ASSERT_EQ(rec.Received().size(), 1u);
    EXPECT_EQ(rec.Received()[0], FIXED_STAMP + " [WARNING]: disk95%");
}

TEST_F(LoggerFixture, MemoryLogger_MoveLinesReturnsAllLines) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "a");
    log.Log(Level::INFO, "b");
    auto lines = log.MoveLines();
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], FIXED_STAMP + " [INFO]: a");
    EXPECT_EQ(lines[1], FIXED_STAMP + " [INFO]: b");
    EXPECT_TRUE(log.Lines().empty());
}

TEST_F(LoggerFixture, MemoryLogger_LoggingWorksAfterMoveLines) {
    MemoryLogger log;
    log.SetClock(FIXED_NOON);
    log.Log(Level::INFO, "a");
    log.MoveLines();
    log.Log(Level::INFO, "b");
    ASSERT_EQ(log.Lines().size(), 1u);
    EXPECT_EQ(log.Lines()[0], FIXED_STAMP + " [INFO]: b");
}
