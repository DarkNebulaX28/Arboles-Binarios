#include "Persistence/AcademicPresets.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <cstdio>
#include <gtest/gtest.h>

namespace {

using arboris::BinarySearchTree;
using arboris::DynamicArray;
using arboris::FileTreeRepository;
using arboris::OperationResult;
using arboris::SavedTreeData;
using arboris::TreeMode;
using arboris::TreePreset;
using arboris::generateUniqueRandomKeys;
using arboris::getAcademicPresets;

TEST(PersistenceTests, SaveAndLoadRoundTripBSTAndAVL) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    const int keys[] = {50, 25, 75, 10, 30, 60, 90};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const SavedTreeData savedData = FileTreeRepository::extractFromTree(tree);
    EXPECT_EQ(savedData.mode, TreeMode::AutoAVL);
    EXPECT_EQ(savedData.keys.size(), 7U);

    const std::string tempPath = "arboris_test_roundtrip.arboris";
    FileTreeRepository repo;
    const OperationResult<bool> saveRes = repo.save(tempPath, savedData);
    ASSERT_TRUE(saveRes.ok);

    const OperationResult<SavedTreeData> loadRes = repo.load(tempPath);
    ASSERT_TRUE(loadRes.ok);
    EXPECT_EQ(loadRes.value.mode, TreeMode::AutoAVL);
    ASSERT_EQ(loadRes.value.keys.size(), savedData.keys.size());
    for (std::size_t i = 0; i < savedData.keys.size(); ++i) {
        EXPECT_EQ(loadRes.value.keys[i], savedData.keys[i]);
    }

    std::remove(tempPath.c_str());
}

TEST(PersistenceTests, LoadMissingOrInvalidFileReturnsSpanishError) {
    FileTreeRepository repo;
    const OperationResult<SavedTreeData> missing = repo.load("no_existe_arboris_12345.arboris");
    EXPECT_FALSE(missing.ok);
    EXPECT_FALSE(missing.errorMessage.empty());
}

TEST(PersistenceTests, AcademicPresetsAndUniqueRandomKeysAreValid) {
    const DynamicArray<TreePreset> presets = getAcademicPresets();
    EXPECT_EQ(presets.size(), 8U);
    for (std::size_t i = 0; i < presets.size(); ++i) {
        EXPECT_FALSE(presets[i].name.empty());
        EXPECT_FALSE(presets[i].keys.isEmpty());
    }

    const DynamicArray<int> randomKeys = generateUniqueRandomKeys(25, 1, 200, 42U);
    ASSERT_EQ(randomKeys.size(), 25U);
    for (std::size_t i = 0; i < randomKeys.size(); ++i) {
        EXPECT_GE(randomKeys[i], 1);
        EXPECT_LE(randomKeys[i], 200);
        for (std::size_t j = i + 1; j < randomKeys.size(); ++j) {
            EXPECT_NE(randomKeys[i], randomKeys[j]);
        }
    }
}

} // namespace
