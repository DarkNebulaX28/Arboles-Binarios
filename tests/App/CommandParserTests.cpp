#include "App/CommandParser.hpp"

#include <gtest/gtest.h>

namespace {

using arboris::ParsedCommand;
using arboris::QuickCommandKind;
using arboris::parseQuickCommand;

TEST(CommandParserTests, ParsesValidCommandsAndAliases) {
    const ParsedCommand ins = parseQuickCommand("ins 50, 25, 75");
    EXPECT_EQ(ins.kind, QuickCommandKind::Insert);
    EXPECT_EQ(ins.argument, "50, 25, 75");

    const ParsedCommand del = parseQuickCommand("DEL 25");
    EXPECT_EQ(del.kind, QuickCommandKind::Remove);
    EXPECT_TRUE(del.hasFirstInt);
    EXPECT_EQ(del.firstInt, 25);

    const ParsedCommand bfs = parseQuickCommand("bfs 30");
    EXPECT_EQ(bfs.kind, QuickCommandKind::SearchBFS);
    EXPECT_TRUE(bfs.hasFirstInt);
    EXPECT_EQ(bfs.firstInt, 30);

    const ParsedCommand bfsAll = parseQuickCommand("bfs");
    EXPECT_EQ(bfsAll.kind, QuickCommandKind::SearchBFS);
    EXPECT_FALSE(bfsAll.hasFirstInt);

    const ParsedCommand lca = parseQuickCommand("lca 10 30");
    EXPECT_EQ(lca.kind, QuickCommandKind::LcaPath);
    EXPECT_TRUE(lca.hasFirstInt);
    EXPECT_TRUE(lca.hasSecondInt);
    EXPECT_EQ(lca.firstInt, 10);
    EXPECT_EQ(lca.secondInt, 30);

    EXPECT_EQ(parseQuickCommand("inorden").kind, QuickCommandKind::TraverseInOrder);
    EXPECT_EQ(parseQuickCommand("deshacer").kind, QuickCommandKind::Undo);
    EXPECT_EQ(parseQuickCommand("rehacer").kind, QuickCommandKind::Redo);
    EXPECT_EQ(parseQuickCommand("comparar").kind, QuickCommandKind::ToggleCompare);
    EXPECT_EQ(parseQuickCommand("svg mi_grafico.svg").kind, QuickCommandKind::ExportSvg);
}

TEST(CommandParserTests, RejectsInvalidSyntaxAndMissingArguments) {
    EXPECT_EQ(parseQuickCommand("   ").kind, QuickCommandKind::Invalid);
    EXPECT_EQ(parseQuickCommand("ins").kind, QuickCommandKind::Invalid);
    EXPECT_EQ(parseQuickCommand("del abc").kind, QuickCommandKind::Invalid);
    EXPECT_EQ(parseQuickCommand("lca 10").kind, QuickCommandKind::Invalid);
    EXPECT_EQ(parseQuickCommand("aleatorio 999").kind, QuickCommandKind::Invalid);
    EXPECT_EQ(parseQuickCommand("desconocido").kind, QuickCommandKind::Invalid);
}

} // namespace
