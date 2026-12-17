#include "App/CliOptions.hpp"

#include <gtest/gtest.h>
#include <string>

namespace {

using arboris::CliOptions;
using arboris::buildHelpText;
using arboris::buildVersionText;
using arboris::parseCliArguments;

TEST(CliOptionsTests, ParsesValidFlagsAndValues) {
    char arg0[] = "arboris";
    char arg1[] = "--debug";
    char arg2[] = "--theme";
    char arg3[] = "light";
    char arg4[] = "--load";
    char arg5[] = "mi_arbol.arboris";
    char* argv[] = {arg0, arg1, arg2, arg3, arg4, arg5};

    const CliOptions opts = parseCliArguments(6, argv);
    EXPECT_EQ(opts.exitCode, 0);
    EXPECT_TRUE(opts.debugMode);
    EXPECT_TRUE(opts.lightTheme);
    EXPECT_TRUE(opts.hasLoadFile);
    EXPECT_EQ(opts.loadFilePath, "mi_arbol.arboris");
}

TEST(CliOptionsTests, ParsesHelpAndVersion) {
    char arg0[] = "arboris";
    char argH[] = "--help";
    char* argvH[] = {arg0, argH};
    const CliOptions helpOpts = parseCliArguments(2, argvH);
    EXPECT_EQ(helpOpts.exitCode, 0);
    EXPECT_TRUE(helpOpts.showHelp);
    EXPECT_NE(buildHelpText().find("--theme"), std::string::npos);

    char argV[] = "--version";
    char* argvV[] = {arg0, argV};
    const CliOptions verOpts = parseCliArguments(2, argvV);
    EXPECT_EQ(verOpts.exitCode, 0);
    EXPECT_TRUE(verOpts.showVersion);
    EXPECT_NE(buildVersionText().find("Arboris"), std::string::npos);
}

TEST(CliOptionsTests, RejectsInvalidFlagsAndMissingValuesWithExit2) {
    char arg0[] = "arboris";
    char badFlag[] = "--desconocido";
    char* argv1[] = {arg0, badFlag};
    EXPECT_EQ(parseCliArguments(2, argv1).exitCode, 2);

    char themeFlag[] = "--theme";
    char badTheme[] = "azul";
    char* argv2[] = {arg0, themeFlag, badTheme};
    EXPECT_EQ(parseCliArguments(3, argv2).exitCode, 2);

    char loadFlag[] = "--load";
    char* argv3[] = {arg0, loadFlag};
    EXPECT_EQ(parseCliArguments(2, argv3).exitCode, 2);
}

} // namespace
