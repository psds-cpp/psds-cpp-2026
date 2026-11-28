#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cctype>
#include <initializer_list>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "commands.cpp"

using ::testing::AllOf;
using ::testing::HasSubstr;

namespace {

std::vector<std::string> Split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (const char symbol : text) {
        if (symbol == separator) {
            parts.push_back(current);
            current.clear();
        } else {
            current += symbol;
        }
    }
    parts.push_back(current);
    return parts;
}

class BoomCommand : public ICommand {
public:
    std::string GetName() const override { return "boom"; }
    std::string GetDescription() const override { return "always fails"; }
    std::string GetUsage() const override { return "boom"; }

private:
    Result doExecute(const std::vector<std::string>&) const override {
        return Result::Fail("everything is broken");
    }
};

class EchoCommand : public ICommand {
public:
    std::string GetName() const override { return "echo"; }
    std::string GetDescription() const override { return "repeats arguments"; }
    std::string GetUsage() const override { return "echo [<text>...]"; }

private:
    Result doExecute(const std::vector<std::string>& args) const override {
        std::string text;
        for (std::size_t i = 0; i < args.size(); ++i) {
            if (i != 0) {
                text += ',';
            }
            text += args[i];
        }
        return Result::Ok(text);
    }
};

}  // namespace

class CommandsTest : public ::testing::Test {
protected:
    std::string Run(const std::vector<std::string>& args) {
        std::ostringstream out;
        Context ctx{out};
        client_.RunOnce(ctx, args);
        return out.str();
    }

    static std::string Payload(const std::string& output, const std::string& prefix) {
        std::string text = output;
        if (!text.empty() && text.back() == '\n') {
            text.pop_back();
        }
        EXPECT_EQ(text.rfind(prefix, 0), 0u) << "output: " << output;
        if (text.rfind(prefix, 0) != 0) {
            return "<unexpected prefix>";
        }
        return text.substr(prefix.size());
    }

    static void ExpectDigits(const std::string& text,
                             std::initializer_list<std::size_t> positions) {
        for (const std::size_t index : positions) {
            EXPECT_TRUE(std::isdigit(static_cast<unsigned char>(text[index])))
                << "index " << index << " in \"" << text << "\"";
        }
    }

    static int Field(const std::string& text, std::size_t pos, std::size_t len) {
        return std::stoi(text.substr(pos, len));
    }

    Client client_;
};

TEST_F(CommandsTest, Interface_IsAbstract) {
    EXPECT_TRUE(std::is_abstract_v<ICommand>);
}

TEST_F(CommandsTest, Interface_HasVirtualDestructor) {
    EXPECT_TRUE(std::has_virtual_destructor_v<ICommand>);
}

TEST_F(CommandsTest, Execute_FormatsSuccessWithMainName) {
    EchoCommand command;
    std::ostringstream out;
    Context ctx{out};
    command.Execute(ctx, {"a", "b"});
    EXPECT_EQ(out.str(), "echo: a,b\n");
}

TEST_F(CommandsTest, Execute_FormatsErrorWithMainName) {
    BoomCommand command;
    std::ostringstream out;
    Context ctx{out};
    command.Execute(ctx, {});
    EXPECT_EQ(out.str(), "ERROR boom: everything is broken\n");
}

TEST_F(CommandsTest, Execute_EmptyResultStillHasPrefixAndNewline) {
    EchoCommand command;
    std::ostringstream out;
    Context ctx{out};
    command.Execute(ctx, {});
    EXPECT_EQ(out.str(), "echo: \n");
}

std::vector<std::unique_ptr<ICommand>> MakeCommands() {
    std::vector<std::unique_ptr<ICommand>> commands;
    commands.push_back(std::make_unique<GetTimeCommand>());
    commands.push_back(std::make_unique<GetRndCommand>());
    commands.push_back(std::make_unique<GetRangeCommand>());
    commands.push_back(std::make_unique<ToUpperCommand>());
    commands.push_back(std::make_unique<ToCamelCommand>());
    return commands;
}

TEST_F(CommandsTest, Metadata_GetTime) {
    const GetTimeCommand command;
    EXPECT_EQ(command.GetName(), "get_time");
    EXPECT_EQ(command.GetAliases(), std::vector<std::string>{"time"});
    EXPECT_GT(command.GetDescription().size(), 10u);
    EXPECT_THAT(command.GetUsage(),
                AllOf(HasSubstr("--time"), HasSubstr("-t"),
                      HasSubstr("--date"), HasSubstr("-d")));
}

TEST_F(CommandsTest, Metadata_GetRnd) {
    const GetRndCommand command;
    EXPECT_EQ(command.GetName(), "get_rnd");
    EXPECT_EQ(command.GetAliases(), std::vector<std::string>{"rnd"});
    EXPECT_GT(command.GetDescription().size(), 10u);
    EXPECT_THAT(command.GetUsage(),
                AllOf(HasSubstr("--seed"), HasSubstr("-s"),
                      HasSubstr("<min_value>"), HasSubstr("<max_value>")));
}

TEST_F(CommandsTest, Metadata_GetRange) {
    const GetRangeCommand command;
    EXPECT_EQ(command.GetName(), "get_range");
    EXPECT_EQ(command.GetAliases(), std::vector<std::string>{"range"});
    EXPECT_GT(command.GetDescription().size(), 10u);
    EXPECT_THAT(command.GetUsage(),
                AllOf(HasSubstr("<begin>"), HasSubstr("<end>"), HasSubstr("<step>")));
}

TEST_F(CommandsTest, Metadata_ToUpper) {
    const ToUpperCommand command;
    EXPECT_EQ(command.GetName(), "to_upper");
    EXPECT_TRUE(command.GetAliases().empty());
    EXPECT_GT(command.GetDescription().size(), 10u);
    EXPECT_FALSE(command.GetUsage().empty());
}

TEST_F(CommandsTest, Metadata_ToCamel) {
    const ToCamelCommand command;
    EXPECT_EQ(command.GetName(), "to_camel");
    EXPECT_TRUE(command.GetAliases().empty());
    EXPECT_GT(command.GetDescription().size(), 10u);
    EXPECT_THAT(command.GetUsage(), AllOf(HasSubstr("--upper"), HasSubstr("-u")));
}

TEST_F(CommandsTest, Metadata_AllCommandsHaveUniqueNames) {
    std::vector<std::string> names;
    for (const auto& command : MakeCommands()) {
        names.push_back(command->GetName());
    }
    ASSERT_EQ(names.size(), 5u);
    for (std::size_t i = 0; i < names.size(); ++i) {
        EXPECT_FALSE(names[i].empty()) << i;
        for (std::size_t j = i + 1; j < names.size(); ++j) {
            EXPECT_NE(names[i], names[j]) << i << " vs " << j;
        }
    }
}

TEST_F(CommandsTest, Client_GeneralHelpContainsNamesAndDescriptions) {
    const std::string help = Run({"help"});
    for (const auto& command : MakeCommands()) {
        EXPECT_THAT(help, AllOf(HasSubstr(command->GetName()),
                                HasSubstr(command->GetDescription())))
            << command->GetName();
    }
}

TEST_F(CommandsTest, Client_CommandHelpContainsMetadata) {
    for (const auto& command : MakeCommands()) {
        const std::string help = Run({command->GetName(), "--help"});
        EXPECT_THAT(help, AllOf(HasSubstr(command->GetName()),
                                HasSubstr(command->GetDescription()),
                                HasSubstr(command->GetUsage())))
            << command->GetName();
        for (const std::string& alias : command->GetAliases()) {
            EXPECT_THAT(help, HasSubstr(alias)) << command->GetName();
        }
    }
}

TEST_F(CommandsTest, Client_CommandHelpOmitsAliasesLineWhenNoAliases) {
    for (const auto& command : MakeCommands()) {
        if (!command->GetAliases().empty()) {
            continue;
        }
        EXPECT_EQ(Run({command->GetName(), "--help"}).find("aliases"),
                  std::string::npos)
            << command->GetName();
    }
}

TEST_F(CommandsTest, GetTime_DefaultFormatMatchesPattern) {
    const std::string stamp = Payload(Run({"get_time"}), "get_time: ");
    ASSERT_EQ(stamp.size(), 19u);
    EXPECT_EQ(stamp[4], '-');
    EXPECT_EQ(stamp[7], '-');
    EXPECT_EQ(stamp[10], ' ');
    EXPECT_EQ(stamp[13], ':');
    EXPECT_EQ(stamp[16], ':');
    ExpectDigits(stamp, {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18});
    EXPECT_GE(Field(stamp, 5, 2), 1);
    EXPECT_LE(Field(stamp, 5, 2), 12);
    EXPECT_GE(Field(stamp, 8, 2), 1);
    EXPECT_LE(Field(stamp, 8, 2), 31);
    EXPECT_LE(Field(stamp, 11, 2), 23);
    EXPECT_LE(Field(stamp, 14, 2), 59);
    EXPECT_LE(Field(stamp, 17, 2), 59);
}

TEST_F(CommandsTest, GetTime_LongTimeOptionMatchesPattern) {
    const std::string stamp = Payload(Run({"get_time", "--time"}), "get_time: ");
    ASSERT_EQ(stamp.size(), 8u);
    EXPECT_EQ(stamp[2], ':');
    EXPECT_EQ(stamp[5], ':');
    ExpectDigits(stamp, {0, 1, 3, 4, 6, 7});
    EXPECT_LE(Field(stamp, 0, 2), 23);
    EXPECT_LE(Field(stamp, 3, 2), 59);
    EXPECT_LE(Field(stamp, 6, 2), 59);
}

TEST_F(CommandsTest, GetTime_ShortTimeOptionMatchesPattern) {
    const std::string stamp = Payload(Run({"get_time", "-t"}), "get_time: ");
    ASSERT_EQ(stamp.size(), 8u);
    EXPECT_EQ(stamp[2], ':');
    EXPECT_EQ(stamp[5], ':');
    ExpectDigits(stamp, {0, 1, 3, 4, 6, 7});
}

TEST_F(CommandsTest, GetTime_LongDateOptionMatchesPattern) {
    const std::string stamp = Payload(Run({"get_time", "--date"}), "get_time: ");
    ASSERT_EQ(stamp.size(), 10u);
    EXPECT_EQ(stamp[4], '-');
    EXPECT_EQ(stamp[7], '-');
    ExpectDigits(stamp, {0, 1, 2, 3, 5, 6, 8, 9});
    EXPECT_GE(Field(stamp, 5, 2), 1);
    EXPECT_LE(Field(stamp, 5, 2), 12);
    EXPECT_GE(Field(stamp, 8, 2), 1);
    EXPECT_LE(Field(stamp, 8, 2), 31);
}

TEST_F(CommandsTest, GetTime_ShortDateOptionMatchesPattern) {
    const std::string stamp = Payload(Run({"get_time", "-d"}), "get_time: ");
    ASSERT_EQ(stamp.size(), 10u);
    EXPECT_EQ(stamp[4], '-');
    EXPECT_EQ(stamp[7], '-');
}

TEST_F(CommandsTest, GetTime_TimeThenDateKeepsOrder) {
    const std::vector<std::string> parts =
        Split(Payload(Run({"get_time", "-t", "-d"}), "get_time: "), ' ');
    ASSERT_EQ(parts.size(), 2u);
    EXPECT_EQ(parts[0].size(), 8u);
    EXPECT_EQ(parts[0][2], ':');
    EXPECT_EQ(parts[1].size(), 10u);
    EXPECT_EQ(parts[1][4], '-');
}

TEST_F(CommandsTest, GetTime_DateThenTimeKeepsOrder) {
    const std::vector<std::string> parts =
        Split(Payload(Run({"get_time", "-d", "-t"}), "get_time: "), ' ');
    ASSERT_EQ(parts.size(), 2u);
    EXPECT_EQ(parts[0].size(), 10u);
    EXPECT_EQ(parts[0][4], '-');
    EXPECT_EQ(parts[1].size(), 8u);
    EXPECT_EQ(parts[1][2], ':');
}

TEST_F(CommandsTest, GetTime_MixedLongOptionsKeepOrder) {
    const std::vector<std::string> parts =
        Split(Payload(Run({"get_time", "--date", "--time"}), "get_time: "), ' ');
    ASSERT_EQ(parts.size(), 2u);
    EXPECT_EQ(parts[0].size(), 10u);
    EXPECT_EQ(parts[1].size(), 8u);
}

TEST_F(CommandsTest, GetTime_DuplicateOptionIsNotRepeated) {
    EXPECT_EQ(Payload(Run({"get_time", "-t", "-t"}), "get_time: ").size(), 8u);
    EXPECT_EQ(Payload(Run({"get_time", "-t", "-t", "-t"}), "get_time: ").size(), 8u);
    EXPECT_EQ(Payload(Run({"get_time", "-d", "-t", "-d"}), "get_time: ").size(), 19u);
}

TEST_F(CommandsTest, GetTime_UnknownOptionIsError) {
    const std::string line = Run({"get_time", "--bad"});
    EXPECT_EQ(line.rfind("ERROR get_time: ", 0), 0u);
    EXPECT_GT(line.size(), std::string("ERROR get_time: \n").size());
}

TEST_F(CommandsTest, GetTime_AliasWorks) {
    EXPECT_EQ(Run({"time"}).rfind("get_time: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_DefaultValueFitsInt) {
    for (int attempt = 0; attempt < 20; ++attempt) {
        const std::string text = Payload(Run({"get_rnd"}), "get_rnd: ");
        long long value = 0;
        ASSERT_NO_THROW(value = std::stoll(text));
        EXPECT_GE(value, static_cast<long long>(std::numeric_limits<int>::min()));
        EXPECT_LE(value, static_cast<long long>(std::numeric_limits<int>::max()));
    }
}

TEST_F(CommandsTest, GetRnd_ValuesStayInsideExplicitRange) {
    for (int attempt = 0; attempt < 50; ++attempt) {
        const std::string text = Payload(Run({"get_rnd", "-5", "5"}), "get_rnd: ");
        long long value = 0;
        ASSERT_NO_THROW(value = std::stoll(text));
        EXPECT_GE(value, -5);
        EXPECT_LE(value, 5);
    }
}

TEST_F(CommandsTest, GetRnd_PositiveSingleArgumentIsUpperBound) {
    for (int attempt = 0; attempt < 50; ++attempt) {
        const std::string text = Payload(Run({"get_rnd", "3"}), "get_rnd: ");
        long long value = 0;
        ASSERT_NO_THROW(value = std::stoll(text));
        EXPECT_GE(value, 0);
        EXPECT_LE(value, 3);
    }
}

TEST_F(CommandsTest, GetRnd_NegativeSingleArgumentIsLowerBound) {
    for (int attempt = 0; attempt < 50; ++attempt) {
        const std::string text = Payload(Run({"get_rnd", "-3"}), "get_rnd: ");
        long long value = 0;
        ASSERT_NO_THROW(value = std::stoll(text));
        EXPECT_GE(value, -3);
        EXPECT_LE(value, 0);
    }
}

TEST_F(CommandsTest, GetRnd_ZeroSingleArgumentGivesZero) {
    EXPECT_EQ(Payload(Run({"get_rnd", "0"}), "get_rnd: "), "0");
}

TEST_F(CommandsTest, GetRnd_EqualBoundsGiveExactValue) {
    EXPECT_EQ(Payload(Run({"get_rnd", "7", "7"}), "get_rnd: "), "7");
    EXPECT_EQ(Payload(Run({"get_rnd", "-2", "-2"}), "get_rnd: "), "-2");
}

TEST_F(CommandsTest, GetRnd_SameSeedIsReproducible) {
    const std::string first = Payload(Run({"get_rnd", "--seed", "42"}), "get_rnd: ");
    const std::string second = Payload(Run({"get_rnd", "--seed", "42"}), "get_rnd: ");
    EXPECT_EQ(first, second);
}

TEST_F(CommandsTest, GetRnd_SameSeedWithRangeIsReproducible) {
    const std::string first =
        Payload(Run({"get_rnd", "0", "1000000", "--seed", "13"}), "get_rnd: ");
    const std::string second =
        Payload(Run({"get_rnd", "0", "1000000", "--seed", "13"}), "get_rnd: ");
    EXPECT_EQ(first, second);
}

TEST_F(CommandsTest, GetRnd_ShortSeedOptionWorks) {
    const std::string first = Payload(Run({"get_rnd", "0", "9", "-s", "7"}), "get_rnd: ");
    const std::string second = Payload(Run({"get_rnd", "0", "9", "-s", "7"}), "get_rnd: ");
    EXPECT_EQ(first, second);
}

TEST_F(CommandsTest, GetRnd_SeedAfterSinglePositionalWorks) {
    const std::string first = Payload(Run({"get_rnd", "5", "--seed", "3"}), "get_rnd: ");
    const std::string second = Payload(Run({"get_rnd", "5", "--seed", "3"}), "get_rnd: ");
    EXPECT_EQ(first, second);
    long long value = 0;
    ASSERT_NO_THROW(value = std::stoll(first));
    EXPECT_GE(value, 0);
    EXPECT_LE(value, 5);
}

TEST_F(CommandsTest, GetRnd_SeedWithoutPositionalsIsReproducible) {
    const std::string first = Payload(Run({"get_rnd", "--seed", "99"}), "get_rnd: ");
    const std::string second = Payload(Run({"get_rnd", "--seed", "99"}), "get_rnd: ");
    EXPECT_EQ(first, second);
}

TEST_F(CommandsTest, GetRnd_SeedKeepsResultInRange) {
    for (int attempt = 0; attempt < 20; ++attempt) {
        const std::string text =
            Payload(Run({"get_rnd", "1", "3", "--seed", std::to_string(attempt)}),
                    "get_rnd: ");
        long long value = 0;
        ASSERT_NO_THROW(value = std::stoll(text));
        EXPECT_GE(value, 1);
        EXPECT_LE(value, 3);
    }
}

TEST_F(CommandsTest, GetRnd_SeedWithoutValueIsError) {
    EXPECT_EQ(Run({"get_rnd", "--seed"}).rfind("ERROR get_rnd: ", 0), 0u);
    EXPECT_EQ(Run({"get_rnd", "1", "3", "-s"}).rfind("ERROR get_rnd: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_NonNumericSeedIsError) {
    EXPECT_EQ(Run({"get_rnd", "--seed", "abc"}).rfind("ERROR get_rnd: ", 0), 0u);
    EXPECT_EQ(Run({"get_rnd", "1", "3", "-s", "xyz"}).rfind("ERROR get_rnd: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_ArgumentsAfterSeedValueAreError) {
    EXPECT_EQ(Run({"get_rnd", "--seed", "5", "1", "3"}).rfind("ERROR get_rnd: ", 0), 0u);
    EXPECT_EQ(Run({"get_rnd", "1", "--seed", "5", "3"}).rfind("ERROR get_rnd: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_NonNumberIsError) {
    const std::string line = Run({"get_rnd", "abc"});
    EXPECT_EQ(line.rfind("ERROR get_rnd: ", 0), 0u);
    EXPECT_GT(line.size(), std::string("ERROR get_rnd: \n").size());
}

TEST_F(CommandsTest, GetRnd_MinGreaterThanMaxIsError) {
    EXPECT_EQ(Run({"get_rnd", "10", "1"}).rfind("ERROR get_rnd: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_TooManyArgumentsIsError) {
    EXPECT_EQ(Run({"get_rnd", "1", "2", "3"}).rfind("ERROR get_rnd: ", 0), 0u);
}

TEST_F(CommandsTest, GetRnd_AliasWorks) {
    EXPECT_EQ(Payload(Run({"rnd", "4", "4"}), "get_rnd: "), "4");
}

TEST_F(CommandsTest, GetRange_AscendingRange) {
    EXPECT_EQ(Payload(Run({"get_range", "1", "5"}), "get_range: "), "1, 2, 3, 4");
}

TEST_F(CommandsTest, GetRange_DescendingRange) {
    EXPECT_EQ(Payload(Run({"get_range", "5", "1"}), "get_range: "), "5, 4, 3, 2");
}

TEST_F(CommandsTest, GetRange_EndIsExcluded) {
    EXPECT_EQ(Payload(Run({"get_range", "0", "3"}), "get_range: "), "0, 1, 2");
}

TEST_F(CommandsTest, GetRange_ExplicitPositiveStep) {
    EXPECT_EQ(Payload(Run({"get_range", "0", "10", "3"}), "get_range: "), "0, 3, 6, 9");
}

TEST_F(CommandsTest, GetRange_ExplicitNegativeStep) {
    EXPECT_EQ(Payload(Run({"get_range", "10", "0", "-3"}), "get_range: "),
              "10, 7, 4, 1");
}

TEST_F(CommandsTest, GetRange_StepLargerThanRangeKeepsStart) {
    EXPECT_EQ(Payload(Run({"get_range", "0", "3", "10"}), "get_range: "), "0");
}

TEST_F(CommandsTest, GetRange_EqualBoundsGiveEmpty) {
    EXPECT_EQ(Payload(Run({"get_range", "4", "4"}), "get_range: "), "empty");
}

TEST_F(CommandsTest, GetRange_EmptyWithWrongStepDirection) {
    EXPECT_EQ(Payload(Run({"get_range", "0", "5", "-1"}), "get_range: "), "empty");
    EXPECT_EQ(Payload(Run({"get_range", "3", "2", "1"}), "get_range: "), "empty");
}

TEST_F(CommandsTest, GetRange_NegativeBounds) {
    EXPECT_EQ(Payload(Run({"get_range", "-3", "2"}), "get_range: "),
              "-3, -2, -1, 0, 1");
}

TEST_F(CommandsTest, GetRange_OneByOneRange) {
    EXPECT_EQ(Payload(Run({"get_range", "0", "2"}), "get_range: "), "0, 1");
}

TEST_F(CommandsTest, GetRange_NoArgumentsIsError) {
    const std::string line = Run({"get_range"});
    EXPECT_EQ(line.rfind("ERROR get_range: ", 0), 0u);
    EXPECT_GT(line.size(), std::string("ERROR get_range: \n").size());
}

TEST_F(CommandsTest, GetRange_OneArgumentIsError) {
    EXPECT_EQ(Run({"get_range", "5"}).rfind("ERROR get_range: ", 0), 0u);
}

TEST_F(CommandsTest, GetRange_ZeroStepIsError) {
    EXPECT_EQ(Run({"get_range", "1", "5", "0"}).rfind("ERROR get_range: ", 0), 0u);
}

TEST_F(CommandsTest, GetRange_NonNumberIsError) {
    EXPECT_EQ(Run({"get_range", "a", "5"}).rfind("ERROR get_range: ", 0), 0u);
    EXPECT_EQ(Run({"get_range", "1", "b"}).rfind("ERROR get_range: ", 0), 0u);
    EXPECT_EQ(Run({"get_range", "1", "5", "c"}).rfind("ERROR get_range: ", 0), 0u);
}

TEST_F(CommandsTest, GetRange_AliasWorks) {
    EXPECT_EQ(Payload(Run({"range", "1", "4"}), "get_range: "), "1, 2, 3");
}

TEST_F(CommandsTest, ToUpper_SingleWord) {
    EXPECT_EQ(Payload(Run({"to_upper", "hello"}), "to_upper: "), "HELLO");
}

TEST_F(CommandsTest, ToUpper_OnlyAsciiLettersChange) {
    EXPECT_EQ(Payload(Run({"to_upper", "a-b_c1"}), "to_upper: "), "A-B_C1");
}

TEST_F(CommandsTest, ToUpper_NonAsciiLeftAsIs) {
    EXPECT_EQ(Payload(Run({"to_upper", "привет"}), "to_upper: "), "привет");
}

TEST_F(CommandsTest, ToUpper_SeveralArgumentsJoinedWithSpace) {
    EXPECT_EQ(Payload(Run({"to_upper", "a", "b", "c"}), "to_upper: "), "A B C");
}

TEST_F(CommandsTest, ToUpper_KeepsSpacesInsideArgument) {
    EXPECT_EQ(Payload(Run({"to_upper", "a b"}), "to_upper: "), "A B");
}

TEST_F(CommandsTest, ToUpper_NoArgumentsGiveEmptyResult) {
    EXPECT_EQ(Run({"to_upper"}), "to_upper: \n");
}

TEST_F(CommandsTest, ToUpper_NeverFails) {
    EXPECT_EQ(Run({"to_upper", "", "-x", "--bad"}).rfind("ERROR", 0),
              std::string::npos);
}

TEST_F(CommandsTest, ToCamel_SnakeToCamel) {
    EXPECT_EQ(Payload(Run({"to_camel", "hello_world"}), "to_camel: "), "helloWorld");
}

TEST_F(CommandsTest, ToCamel_ThreeParts) {
    EXPECT_EQ(Payload(Run({"to_camel", "one_two_three"}), "to_camel: "),
              "oneTwoThree");
}

TEST_F(CommandsTest, ToCamel_SingleWordStaysLowerCase) {
    EXPECT_EQ(Payload(Run({"to_camel", "hello"}), "to_camel: "), "hello");
}

TEST_F(CommandsTest, ToCamel_UpperFlagAsFirstArgument) {
    EXPECT_EQ(Payload(Run({"to_camel", "--upper", "hello_world"}), "to_camel: "),
              "HelloWorld");
    EXPECT_EQ(Payload(Run({"to_camel", "-u", "a_b_c"}), "to_camel: "), "ABC");
}

TEST_F(CommandsTest, ToCamel_UpperFlagNotFirstIsPlainText) {
    EXPECT_EQ(Payload(Run({"to_camel", "hello_world", "-u"}), "to_camel: "),
              "helloWorld -u");
    EXPECT_EQ(Payload(Run({"to_camel", "hello_world", "--upper"}), "to_camel: "),
              "helloWorld --upper");
}

TEST_F(CommandsTest, ToCamel_UpperFlagAppliesToAllArguments) {
    EXPECT_EQ(Payload(Run({"to_camel", "-u", "a_b", "c_d"}), "to_camel: "), "AB CD");
}

TEST_F(CommandsTest, ToCamel_ExtraUnderscoresIgnored) {
    EXPECT_EQ(Payload(Run({"to_camel", "_hello_world_"}), "to_camel: "),
              "helloWorld");
    EXPECT_EQ(Payload(Run({"to_camel", "hello__world"}), "to_camel: "), "helloWorld");
}

TEST_F(CommandsTest, ToCamel_LeadingUnderscoreWithUpperFlag) {
    EXPECT_EQ(Payload(Run({"to_camel", "-u", "_a_b"}), "to_camel: "), "AB");
}

TEST_F(CommandsTest, ToCamel_OnlyUnderscoresGiveEmpty) {
    EXPECT_EQ(Payload(Run({"to_camel", "___"}), "to_camel: "), "");
}

TEST_F(CommandsTest, ToCamel_SeveralArgumentsJoinedWithSpace) {
    EXPECT_EQ(Payload(Run({"to_camel", "a_b", "c_d"}), "to_camel: "), "aB cD");
}

TEST_F(CommandsTest, ToCamel_NoArgumentsGiveEmptyResult) {
    EXPECT_EQ(Run({"to_camel"}), "to_camel: \n");
}

TEST_F(CommandsTest, ToCamel_UpperFlagAloneGivesEmptyResult) {
    EXPECT_EQ(Run({"to_camel", "-u"}), "to_camel: \n");
}

TEST_F(CommandsTest, ToCamel_NeverFails) {
    EXPECT_EQ(Run({"to_camel", "", "___"}).rfind("ERROR", 0), std::string::npos);
}

TEST_F(CommandsTest, Client_DispatchesByMainName) {
    EXPECT_EQ(Payload(Run({"to_upper", "x"}), "to_upper: "), "X");
}

TEST_F(CommandsTest, Client_DispatchesByAliasButPrintsMainName) {
    EXPECT_EQ(Payload(Run({"time"}), "get_time: ").size(), 19u);
    EXPECT_EQ(Run({"range", "1", "2"}).rfind("get_range: ", 0), 0u);
    EXPECT_EQ(Run({"rnd", "0", "0"}), "get_rnd: 0\n");
}

TEST_F(CommandsTest, Client_AllCommandsAreAvailable) {
    const std::vector<std::vector<std::string>> calls = {
        {"get_time"}, {"get_rnd"}, {"get_range", "1", "2"},
        {"to_upper", "x"}, {"to_camel", "a_b"},
        {"time"}, {"rnd"}, {"range", "1", "2"},
    };
    for (const auto& args : calls) {
        const std::string output = Run(args);
        EXPECT_EQ(output.find("ERROR client"), std::string::npos) << args[0];
        EXPECT_NE(output.find(": "), std::string::npos) << args[0];
        EXPECT_EQ(output.back(), '\n') << args[0];
    }
}

TEST_F(CommandsTest, Client_UnknownCommandMessage) {
    EXPECT_EQ(Run({"nonsense"}), "ERROR client: unknown command \"nonsense\"\n");
}

TEST_F(CommandsTest, Client_UnknownCommandWithArgumentsKeepsOnlyName) {
    EXPECT_EQ(Run({"nonsense", "1", "2"}),
              "ERROR client: unknown command \"nonsense\"\n");
}

TEST_F(CommandsTest, Client_EmptyInputWritesNothing) {
    EXPECT_EQ(Run({}), "");
}

TEST_F(CommandsTest, Client_AllHelpFlagsAreEquivalent) {
    const std::string long_form = Run({"help"});
    EXPECT_EQ(Run({"--help"}), long_form);
    EXPECT_EQ(Run({"-h"}), long_form);
}

TEST_F(CommandsTest, Client_CommandHelpThroughAliasUsesMainName) {
    EXPECT_EQ(Run({"time", "-h"}), Run({"get_time", "-h"}));
    EXPECT_EQ(Run({"range", "--help"}), Run({"get_range", "--help"}));
}

TEST_F(CommandsTest, Client_ShortHelpFlagIsNotTreatedAsOption) {
    const std::string line = Run({"get_time", "-h"});
    EXPECT_EQ(line.rfind("get_time - ", 0), 0u);
    EXPECT_EQ(line.find("ERROR"), std::string::npos);
}

TEST_F(CommandsTest, Client_OnlyOneCommandIsExecuted) {
    EXPECT_EQ(Payload(Run({"to_upper", "help"}), "to_upper: "), "HELP");
}

TEST_F(CommandsTest, Client_HelpWordAfterCommandIsJustArgument) {
    EXPECT_EQ(Payload(Run({"to_camel", "help_me"}), "to_camel: "), "helpMe");
}

TEST_F(CommandsTest, Client_ResultAlwaysEndsWithNewline) {
    const std::vector<std::vector<std::string>> calls = {
        {"get_time"}, {"get_rnd", "0", "0"}, {"get_range", "1", "3"},
        {"to_upper", "x"}, {"to_camel", "a_b"}, {"help"}, {"unknown"},
    };
    for (const auto& args : calls) {
        const std::string output = Run(args);
        ASSERT_FALSE(output.empty()) << args[0];
        EXPECT_EQ(output.back(), '\n') << args[0];
    }
}
