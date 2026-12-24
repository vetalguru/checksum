#include "cli.hpp"

#include <cstdio>
#include <filesystem>
#include <memory>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

// A second source file with the header: the program must still link.
#include <crc.hpp>

namespace {

const std::string DATA_FILE = CHECKSUM_TEST_DATA "/check.txt"; // holds 123456789

struct Result {
    int exit_code;
    std::string output;
    std::string errors;
};

Result run(const std::vector<std::string>& args, const std::string& input = "") {
    const std::unique_ptr<std::FILE, int (*)(std::FILE*)> stream(std::tmpfile(), &std::fclose);
    if (!stream || std::fputs(input.c_str(), stream.get()) < 0 || std::fseek(stream.get(), 0, SEEK_SET) != 0) {
        throw std::runtime_error("no temporary file");
    }
    std::ostringstream output;
    std::ostringstream errors;
    const int exit_code = cli::run(args, stream.get(), output, errors);
    return {exit_code, output.str(), errors.str()};
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

} // namespace

TEST(CliTest, EveryAlgorithm) {
    EXPECT_EQ(run({DATA_FILE}).output, "cbf43926  " + DATA_FILE + "\n");
    EXPECT_EQ(run({"-a", "crc32", DATA_FILE}).output, "cbf43926  " + DATA_FILE + "\n");
    EXPECT_EQ(run({"-a", "crc32c", DATA_FILE}).output, "e3069283  " + DATA_FILE + "\n");
    EXPECT_EQ(run({"--algorithm", "crc64-iso", DATA_FILE}).output, "b90956c775a41001  " + DATA_FILE + "\n");
    EXPECT_EQ(run({DATA_FILE, "-a", "crc64-ecma"}).output, "995dc9bbdf1939fa  " + DATA_FILE + "\n");
}

TEST(CliTest, LeadingZerosStay) {
    EXPECT_EQ(run({}).output, "00000000  -\n");
    EXPECT_EQ(run({"-a", "crc64-iso"}).output, "0000000000000000  -\n");
}

TEST(CliTest, StandardInput) {
    EXPECT_EQ(run({}, "123456789").output, "cbf43926  -\n");
    EXPECT_EQ(run({DATA_FILE, "-"}, "123456789").output, "cbf43926  " + DATA_FILE + "\ncbf43926  -\n");
}

TEST(CliTest, OneBadFileDoesNotStopTheOthers) {
    const std::string directory = std::filesystem::temp_directory_path().string();
    const Result result = run({"no_such_file", directory, DATA_FILE});
    EXPECT_EQ(result.exit_code, cli::FILE_ERROR);
    EXPECT_EQ(result.output, "cbf43926  " + DATA_FILE + "\n");
    EXPECT_TRUE(contains(result.errors, "no_such_file")) << result.errors;
    EXPECT_TRUE(contains(result.errors, directory)) << result.errors;
}

TEST(CliTest, FileNameAfterTwoDashes) {
    const Result result = run({"--", "-a"});
    EXPECT_EQ(result.exit_code, cli::FILE_ERROR);
    EXPECT_TRUE(contains(result.errors, "file: -a")) << result.errors;
}

TEST(CliTest, EmptyFileName) {
    EXPECT_EQ(run({""}).exit_code, cli::FILE_ERROR);
}

TEST(CliTest, HelpAndVersion) {
    for (const char* const option : {"-h", "--help"}) {
        const Result result = run({option});
        EXPECT_EQ(result.exit_code, cli::SUCCESS);
        EXPECT_TRUE(contains(result.output, "Usage: checksum"));
    }
    for (const char* const option : {"-V", "--version"}) {
        const Result result = run({option});
        EXPECT_EQ(result.exit_code, cli::SUCCESS);
        EXPECT_EQ(result.output.rfind("checksum ", 0), 0U) << result.output;
    }
}

TEST(CliTest, WrongCommandLine) {
    const std::vector<std::vector<std::string>> wrong = {{"-x"}, {"-a"}, {"-a", "md5", DATA_FILE}};
    for (const auto& args : wrong) {
        const Result result = run(args);
        EXPECT_EQ(result.exit_code, cli::USAGE_ERROR);
        EXPECT_EQ(result.output, "");
        EXPECT_TRUE(contains(result.errors, "--help")) << result.errors;
    }
}

TEST(CliTest, OutputThatCannotBeWritten) {
    std::ostream broken(nullptr);
    std::ostringstream errors;
    EXPECT_EQ(cli::run({DATA_FILE}, stdin, broken, errors), cli::FILE_ERROR);
    EXPECT_TRUE(contains(errors.str(), "cannot write")) << errors.str();
}
