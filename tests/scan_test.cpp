#include <gtest/gtest.h>

#include "scan.hpp"

TEST(ScanTest, ParsesSingleIntWithDefaultFormat) {
    auto res = stdx::scan<int>("42", "{}");
    ASSERT_TRUE(res);
    EXPECT_EQ(std::get<0>(res->values), 42);
}

TEST(ScanTest, ParsesMultipleIntsWithLiterals) {
    auto res = stdx::scan<int, int>("x=10 y=20", "x={} y={}");
    ASSERT_TRUE(res);
    EXPECT_EQ(std::get<0>(res->values), 10);
    EXPECT_EQ(std::get<1>(res->values), 20);
}

TEST(ScanTest, ParsesStringWithPercentSFormat) {
    auto res = stdx::scan<std::string>("name=alice", "name={%s}");
    ASSERT_TRUE(res);
    EXPECT_EQ(std::get<0>(res->values), "alice");
}

TEST(ScanTest, ParsesUnsignedWithPercentUFormat) {
    auto res = stdx::scan<uint32_t>("u=123", "u={%u}");
    ASSERT_TRUE(res);
    EXPECT_EQ(std::get<0>(res->values), 123U);
}

TEST(ScanTest, ParsesFloatWithPercentFFormat) {
    auto res = stdx::scan<double>("pi=3.14", "pi={%f}");
    ASSERT_TRUE(res);
    EXPECT_DOUBLE_EQ(std::get<0>(res->values), 3.14);
}

TEST(ScanTest, ParsesConstInt) {
    auto res = stdx::scan<const int>("42", "{}");
    ASSERT_TRUE(res);
    EXPECT_EQ(std::get<0>(res->values), 42);
}

TEST(ScanTest, ParsesVolatileInt) {
    auto res = stdx::scan<volatile int>("7", "{}");
    ASSERT_TRUE(res);
    EXPECT_EQ(static_cast<int>(std::get<0>(res->values)), 7);
}

TEST(ScanTest, FailsWhenLiteralTextDoesNotMatch) {
    auto res = stdx::scan<int>("a=1", "b={}");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "Unformatted text in input and format string are different");
}

TEST(ScanTest, FailsWhenPlaceholderCountDoesNotMatchTypes) {
    auto res = stdx::scan<int>("1 2", "{} {}");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "input count invalid");
}

TEST(ScanTest, FailsOnInvalidNumberInput) {
    auto res = stdx::scan<int>("abc", "{}");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "input not number");
}

TEST(ScanTest, FailsOnFormatTypeMismatch) {
    auto res = stdx::scan<int>("10", "{%s}");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "fmt not match to type");
}

TEST(ScanTest, FailsWhenTrailingLiteralDoesNotMatch) {
    auto res = stdx::scan<int>("x=10z", "x={}y");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "Unformatted text in input and format string are different");
}

TEST(ScanTest, FailsOnUnsupportedTypeParse) {
    auto res = stdx::scan<char>("a", "{}");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().message, "type parse not implemented");
}
