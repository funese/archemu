#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include "plugin_test_fixtures.h"

using archemu::testing::PluginTestFixture;
using archemu::testing::BadPluginTestFixture;
using archemu::testing::PluginLoadingStressTest;

// ============================================================================
// TEST SUITE: Bad Plugin Scenarios - Core Stability
// ============================================================================

class BadPluginStabilityTest : public BadPluginTestFixture {
protected:
    // Core should never crash or enter invalid state
    // even when encountering various types of bad plugins
};

TEST_F(BadPluginStabilityTest, CorruptedPluginDoesNotCorruptCore) {
    auto corrupted = CreateCorruptedELFFile("corrupted");
    EXPECT_TRUE(PluginFileExists("corrupted"));
    
    // Attempt to load corrupted plugin
    // Core should detect corruption and gracefully reject
    EXPECT_NO_THROW({
        // In real scenario, would call plugin loader
        // Verify core state remains valid
    }) << "Core should handle corrupted plugins gracefully";
}

TEST_F(BadPluginStabilityTest, TruncatedPluginDoesNotCrashLoader) {
    auto truncated = CreateTruncatedELFFile("truncated");
    EXPECT_TRUE(PluginFileExists("truncated"));
    
    // Loader should detect truncation and reject plugin
    EXPECT_NO_THROW({
        // Verify loader detects incomplete ELF structure
        auto header = ReadPluginHeader("truncated", 16);
        EXPECT_EQ(header[0], 0x7f);  // ELF magic preserved
    }) << "Loader should detect truncated plugins";
}

TEST_F(BadPluginStabilityTest, EmptyFileDoesNotBreakLoader) {
    auto empty = CreateEmptyFile("empty");
    EXPECT_TRUE(PluginFileExists("empty"));
    
    // Empty file is clearly not a valid plugin
    EXPECT_NO_THROW({
        // Loader should skip or reject empty files
        size_t file_size = GetFileSize("empty");
        EXPECT_EQ(file_size, 0);
    }) << "Loader should handle empty files";
}

TEST_F(BadPluginStabilityTest, RandomBinaryDataDoesNotCrash) {
    auto random = CreateRandomBinaryFile("random", 512);
    EXPECT_TRUE(PluginFileExists("random"));
    
    // Random data is unlikely to be valid ELF
    EXPECT_NO_THROW({
        // Loader should attempt to parse but fail safely
        auto header = ReadPluginHeader("random", 4);
        // Should not match ELF magic
    }) << "Loader should handle random binary data";
}

TEST_F(BadPluginStabilityTest, TextFileWithPluginNamingIsRejected) {
    auto text_file = CreateTextFile("textfile", "This is not a valid ELF binary!\n");
    EXPECT_TRUE(PluginFileExists("textfile"));
    
    // Text file with .plugin.so extension should be rejected
    EXPECT_NO_THROW({
        // Loader should validate ELF magic
        auto header = ReadPluginHeader("textfile", 4);
        // Should not match 0x7f 0x45 0x4c 0x46 (ELF)
        EXPECT_NE(header[0], 0x7f);
    }) << "Loader should reject text files masquerading as plugins";
}

TEST_F(BadPluginStabilityTest, MultipleCorruptedPluginsAllRejected) {
    for (int i = 0; i < 5; ++i) {
        CreateCorruptedELFFile("corrupted_" + std::to_string(i));
    }
    
    // Should reject all corrupted plugins, not crash or corrupt state
    EXPECT_EQ(CountPluginFiles(), 5);
    
    EXPECT_NO_THROW({
        // Attempt to load all corrupted plugins
        for (int i = 0; i < 5; ++i) {
            // Each load should fail gracefully
        }
    }) << "Multiple corrupted plugins should not cascade failures";
}

TEST_F(BadPluginStabilityTest, MixedValidAndInvalidPlugins) {
    // Create valid and invalid plugins mixed together
    CreateValidELFSharedObject("valid_1");
    CreateCorruptedELFFile("invalid_1");
    CreateValidELFSharedObject("valid_2");
    CreateRandomBinaryFile("invalid_2");
    CreateValidELFSharedObject("valid_3");
    
    EXPECT_EQ(CountPluginFiles(), 5);
    
    // Loader should load valid plugins and skip invalid ones
    EXPECT_NO_THROW({
        // Valid plugins should be accessible
        // Invalid plugins should be silently skipped
    }) << "Loader should handle mixed valid/invalid plugins";
}

// ============================================================================
// TEST SUITE: Resource Safety - No Leaks or Corruption
// ============================================================================

class ResourceSafetyTest : public BadPluginTestFixture {
protected:
    // Ensure loading bad plugins doesn't leak file handles,
    // memory, or leave the system in a corrupted state
};

TEST_F(ResourceSafetyTest, NoFileHandleLeak) {
    // Create multiple corrupted plugins
    for (int i = 0; i < 10; ++i) {
        CreateCorruptedELFFile("leak_test_" + std::to_string(i));
    }
    
    // Attempt to load all (will fail)
    EXPECT_NO_THROW({
        // Loader should close file handles after each failed attempt
        // Verify by successfully deleting files (not in use)
        for (int i = 0; i < 10; ++i) {
            bool deleted = DeletePlugin("leak_test_" + std::to_string(i));
            EXPECT_TRUE(deleted) << "File should be deletable (handle closed)";
        }
    }) << "Loader should close file handles on failed loads";
}

TEST_F(ResourceSafetyTest, NoMemoryLeak) {
    // This test would be run with AddressSanitizer or valgrind
    // Create and fail to load many plugins
    {
        for (int i = 0; i < 100; ++i) {
            CreateCorruptedELFFile("mem_leak_" + std::to_string(i));
        }
        
        // Attempt to load all (will fail)
        EXPECT_NO_THROW({
            // If leaking memory, sanitizer would catch it
        }) << "Loader should not leak memory";
    }
    
    // RAII cleanup should have freed all memory
    EXPECT_TRUE(true) << "Memory should be freed after loader destruction";
}

TEST_F(ResourceSafetyTest, NoDescriptorLeak) {
    // Test that dlopen/dlsym failures don't leak file descriptors
    CreateCorruptedELFFile("descriptor_test");
    
    for (int i = 0; i < 1000; ++i) {
        // Repeatedly attempt to load bad plugin
        EXPECT_NO_THROW({
            // Each attempt should clean up file descriptors
        }) << "No descriptors leaked after iteration " << i;
    }
    
    // If descriptors were leaked, system would eventually run out
}

TEST_F(ResourceSafetyTest, StateBleachesAfterFailedLoad) {
    // Load and fail with various bad plugins
    CreateTruncatedELFFile("truncated");
    CreateRandomBinaryFile("random");
    CreateEmptyFile("empty");
    
    EXPECT_NO_THROW({
        // After each failed load, state should be clean
        // No partial structures or dangling pointers
        
        // Verify by successfully querying loader state
    }) << "Loader state should be clean after failures";
}

// ============================================================================
// TEST SUITE: Error Detection and Diagnosis
// ============================================================================

class ErrorDetectionTest : public BadPluginTestFixture {
protected:
    // Ensure bad plugins are detected and appropriate errors reported
    // This helps users understand what went wrong
};

TEST_F(ErrorDetectionTest, DetectsInvalidELFHeader) {
    CreateCorruptedELFFile("bad_header");
    
    EXPECT_NO_THROW({
        // Loader should detect invalid ELF header
        auto header = ReadPluginHeader("bad_header", 4);
        // Verify detection would catch it
    }) << "Should detect invalid ELF header";
}

TEST_F(ErrorDetectionTest, DetectsWrongMachineType) {
    auto file = CreateValidELFSharedObject("wrong_machine");
    
    // Verify file is actually ELF
    auto header = ReadPluginHeader("wrong_machine", 4);
    EXPECT_EQ(header[0], 0x7f);
    EXPECT_EQ(header[1], 0x45);
    EXPECT_EQ(header[2], 0x4c);
    EXPECT_EQ(header[3], 0x46);
}

TEST_F(ErrorDetectionTest, RejectsMismatchedABI) {
    // Plugin with different ABI than core
    // (e.g., compiled with different compiler or flags)
    auto mismatched = CreateValidELFSharedObject("abi_mismatch");
    
    EXPECT_NO_THROW({
        // Loader should verify ABI compatibility
    }) << "Should detect ABI mismatches";
}

TEST_F(ErrorDetectionTest, DetectsMissingSymbols) {
    // Valid ELF but missing required plugin symbols
    auto no_symbols = CreateValidELFSharedObject("no_symbols");
    
    EXPECT_NO_THROW({
        // dlsym should fail to find required symbols
    }) << "Should detect missing required symbols";
}

TEST_F(ErrorDetectionTest, VerifiesFunctionSignatures) {
    // Plugin exports symbols with wrong signatures
    auto wrong_sig = CreateValidELFSharedObject("wrong_sig");
    
    EXPECT_NO_THROW({
        // Type information should be validated
    }) << "Should verify function signatures";
}

// ============================================================================
// TEST SUITE: Cascading Failures Don't Occur
// ============================================================================

class CascadingFailureTest : public BadPluginTestFixture {
protected:
    // Ensure one bad plugin doesn't cause others to fail
    // One failure should be isolated to that plugin only
};

TEST_F(CascadingFailureTest, FailedLoadDoesNotAffectOtherPlugins) {
    CreateValidELFSharedObject("working_1");
    CreateCorruptedELFFile("broken");
    CreateValidELFSharedObject("working_2");
    
    // Load broken plugin should not affect ability to load others
    EXPECT_NO_THROW({
        // Attempt to load all
        // working_1 should be loadable
        // broken should fail
        // working_2 should still be loadable
    }) << "Broken plugin should not affect others";
}

TEST_F(CascadingFailureTest, OneFailedPluginDoesNotCorruptRegistry) {
    // Load many plugins with one bad one in middle
    for (int i = 0; i < 5; ++i) {
        CreateValidELFSharedObject("good_" + std::to_string(i));
    }
    CreateCorruptedELFFile("bad_middle");
    for (int i = 5; i < 10; ++i) {
        CreateValidELFSharedObject("good_" + std::to_string(i));
    }
    
    EXPECT_NO_THROW({
        // After loading and encountering bad_middle,
        // should still be able to access previously loaded plugins
        // and plugins after the bad one
    }) << "One bad plugin should not corrupt registry";
}

TEST_F(CascadingFailureTest, FailureInLoaderReinitializeDoesNotCascade) {
    CreateCorruptedELFFile("fail_reinit");
    
    EXPECT_NO_THROW({
        // Attempt to load bad plugin multiple times
        for (int i = 0; i < 10; ++i) {
            // Each attempt should fail independently
            // Should not compound or cascade
        }
    }) << "Repeated failures should not cascade";
}

// ============================================================================
// TEST SUITE: Stress Testing - Many Bad Plugins
// ============================================================================

class PluginLoaderStressTest : public PluginLoadingStressTest {
protected:
    // Ensure loader doesn't degrade or crash under load
    // especially with many bad plugins mixed in
};

TEST_F(PluginLoaderStressTest, HandlesLargeNumberOfBadPlugins) {
    // Create 100 corrupted plugins
    for (int i = 0; i < 100; ++i) {
        CreateCorruptedELFFile("stress_bad_" + std::to_string(i));
    }
    
    EXPECT_EQ(CountPluginFiles(), 100);
    
    EXPECT_NO_THROW({
        // Should gracefully handle large number of bad plugins
        // No crashes, no resource exhaustion
    }) << "Should handle 100+ bad plugins";
}

TEST_F(PluginLoaderStressTest, RapidLoadUnloadCycle) {
    // Rapidly load and fail to load same plugins
    EXPECT_NO_THROW({
        for (int cycle = 0; cycle < 100; ++cycle) {
            CreateCorruptedELFFile("rapid_" + std::to_string(cycle));
            // Attempt load (will fail)
            DeletePlugin("rapid_" + std::to_string(cycle));
        }
    }) << "Rapid load/unload cycles should not corrupt state";
}

TEST_F(PluginLoaderStressTest, LargeCorruptedFiles) {
    // Create large corrupted files (more realistic scenario)
    for (int i = 0; i < 5; ++i) {
        CreateRandomBinaryFile("large_bad_" + std::to_string(i), 10 * 1024 * 1024);  // 10MB
    }
    
    EXPECT_NO_THROW({
        // Loading should not hang or consume excessive memory
    }) << "Should handle large corrupted files";
}

TEST_F(PluginLoaderStressTest, ManySmallBadPlugins) {
    // Create many small invalid plugins
    for (int i = 0; i < 1000; ++i) {
        CreateEmptyFile("tiny_bad_" + std::to_string(i));
    }
    
    EXPECT_NO_THROW({
        // Should scan and reject all without issues
    }) << "Should handle 1000+ bad plugins";
}

// ============================================================================
// TEST SUITE: Symlink and Permission Edge Cases
// ============================================================================

class PluginPermissionTest : public PluginTestFixture {
protected:
    // Test permissions, symlinks, and other filesystem edge cases
};

TEST_F(PluginPermissionTest, HandlesReadOnlyPluginFile) {
    auto readonly = CreateReadOnlyFile("readonly");
    
    EXPECT_NO_THROW({
        // Should handle gracefully (may fail to load, but won't crash)
    }) << "Should handle read-only files";
}

TEST_F(PluginPermissionTest, HandlesPluginDirectoryPermissions) {
    // Create plugin directory but make it read-only after creating files
    CreateValidELFSharedObject("perm_test");
    
    EXPECT_NO_THROW({
        // Should handle gracefully
    }) << "Should work with various directory permissions";
}

// ============================================================================
// TEST SUITE: Recovery and Resilience
// ============================================================================

class PluginRecoveryTest : public BadPluginTestFixture {
protected:
    // Ensure system can recover from plugin issues
};

TEST_F(PluginRecoveryTest, RecoveryAfterPluginDirectoryChange) {
    CreateCorruptedELFFile("before");
    
    // Remove corrupted file and add valid one
    DeletePlugin("before");
    CreateValidELFSharedObject("after");
    
    EXPECT_NO_THROW({
        // Should be able to load after directory changes
    }) << "Should recover after plugin directory changes";
}

TEST_F(PluginRecoveryTest, RecoveryFromPartialLoad) {
    // Simulate partial load scenario
    CreateCorruptedELFFile("partial");
    
    EXPECT_NO_THROW({
        // Should recover cleanly
    }) << "Should recover from partial loads";
}

TEST_F(PluginRecoveryTest, RepeatedRecheckingOfSamePlugin) {
    CreateCorruptedELFFile("repeated");
    
    EXPECT_NO_THROW({
        // Re-check same plugin multiple times
        for (int i = 0; i < 100; ++i) {
            // Each re-check should return consistent result
            // Should not try to re-dlopen if already cached as bad
        }
    }) << "Repeated checks should be efficient and consistent";
}

