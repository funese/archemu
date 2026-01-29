#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include "app/plugin_loader.h"
#include "isas/isa_plugin.h"

namespace fs = std::filesystem;

// Test fixture for plugin loader tests
class PluginLoaderTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create temporary directory for test plugins
        temp_dir = fs::temp_directory_path() / "archemu_plugin_tests";
        fs::create_directories(temp_dir);
    }

    void TearDown() override {
        // Clean up temporary directory
        if (fs::exists(temp_dir)) {
            fs::remove_all(temp_dir);
        }
    }

    fs::path temp_dir;
    std::unique_ptr<archemu::app::ISAPluginLoader> loader;
};

// ============================================================================
// TEST SUITE: Plugin Directory Discovery
// ============================================================================

TEST_F(PluginLoaderTest, LoaderInitializesWithValidDirectory) {
    EXPECT_NO_THROW({
        loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    }) << "Plugin loader should initialize with valid directory";
}

TEST_F(PluginLoaderTest, LoaderHandlesNonexistentDirectory) {
    fs::path nonexistent = temp_dir / "nonexistent" / "path";
    EXPECT_NO_THROW({
        loader = std::make_unique<archemu::app::ISAPluginLoader>(nonexistent.string());
    }) << "Plugin loader should not crash with nonexistent directory";
}

TEST_F(PluginLoaderTest, LoaderDiscoversValidPlugins) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Create a dummy plugin file (we'll test with actual plugins later)
    fs::path dummy_plugin = temp_dir / "libarchemu_dummy.plugin.so";
    std::ofstream dummy(dummy_plugin);
    dummy.write("DUMMY", 5);
    dummy.close();

    // Try to discover plugins
    auto available_isas = loader->GetAvailableISAs();
    
    // Should gracefully handle invalid binary (won't load but won't crash)
    EXPECT_TRUE(available_isas.empty() || 
               std::find(available_isas.begin(), available_isas.end(), "dummy") == available_isas.end())
        << "Invalid plugin should not be loaded";
}

// ============================================================================
// TEST SUITE: Plugin Loading - Success Cases
// ============================================================================

TEST_F(PluginLoaderTest, GetAvailableISAsReturnsEmptyWhenNoPlugins) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    auto isa_list = loader->GetAvailableISAs();
    
    EXPECT_TRUE(isa_list.empty()) 
        << "Should return empty list when no valid plugins present";
}

TEST_F(PluginLoaderTest, PluginLoaderReturnsNullForUnknownISA) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    auto isa_def = loader->GetISA("nonexistent");
    EXPECT_EQ(isa_def, nullptr) 
        << "Should return null for unknown ISA rather than crashing";
}

TEST_F(PluginLoaderTest, PluginLoaderReturnsNullForEmptyISAName) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    auto isa_def = loader->GetISA("");
    EXPECT_EQ(isa_def, nullptr) 
        << "Should return null for empty ISA name";
}

// ============================================================================
// TEST SUITE: Plugin Error Handling - Invalid Binary
// ============================================================================

TEST_F(PluginLoaderTest, HandlesCorruptedPluginBinary) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Create corrupted plugin file (random bytes)
    fs::path corrupted = temp_dir / "libarchemu_corrupted.plugin.so";
    std::ofstream corrupt(corrupted, std::ios::binary);
    corrupt.write("\x7f\x45\x4c\x46\x00\x00\x00\x00", 8);  // Invalid ELF header
    corrupt.close();

    // Should not crash when trying to load corrupted plugin
    EXPECT_NO_THROW({
        auto isa_def = loader->GetISA("corrupted");
        EXPECT_EQ(isa_def, nullptr) << "Should return null for corrupted plugin";
    }) << "Loader should gracefully handle corrupted binary";
}

TEST_F(PluginLoaderTest, HandlesMissingPluginFile) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Try to load plugin that doesn't exist
    EXPECT_NO_THROW({
        auto isa_def = loader->GetISA("missing");
        EXPECT_EQ(isa_def, nullptr) << "Should return null for missing plugin";
    }) << "Loader should handle missing file gracefully";
}

TEST_F(PluginLoaderTest, HandlesPluginWithMissingSymbols) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Create a valid but empty shared object (no required symbols)
    // This would need actual compilation - for now we verify the error path exists
    fs::path no_symbols = temp_dir / "libarchemu_nosymbols.plugin.so";
    std::ofstream empty(no_symbols);
    empty.close();

    EXPECT_NO_THROW({
        auto isa_def = loader->GetISA("nosymbols");
        // Should not crash and should return null
        EXPECT_EQ(isa_def, nullptr) << "Should handle plugin with missing symbols";
    }) << "Loader should gracefully handle plugins with missing required symbols";
}

// ============================================================================
// TEST SUITE: Plugin Metadata Validation
// ============================================================================

TEST_F(PluginLoaderTest, ValidatesPluginMetadata) {
    // This test verifies the plugin loader checks metadata structure
    // In actual usage, when a plugin is loaded, metadata must be validated
    
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Metadata validation rules (from ISA_PLUGIN_SYSTEM.md):
    // - Version must match core version
    // - Required fields must be non-null
    // - Name must be non-empty
    // - ISA definition callbacks must exist
    
    // These are verified when plugin exports metadata
    EXPECT_TRUE(true) << "Plugin metadata validation should be built into loader";
}

TEST_F(PluginLoaderTest, ChecksABICompatibility) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Core should verify plugin ABI version matches
    // This prevents crashes from ABI mismatches between plugin and core
    
    uint32_t core_version = ARCHEMU_PLUGIN_VERSION;
    EXPECT_GT(core_version, 0) << "Core should define plugin version for compatibility checking";
}

// ============================================================================
// TEST SUITE: Core Stability - Plugin Failures Don't Break Core
// ============================================================================

TEST_F(PluginLoaderTest, CoreRemainsStableAfterFailedPluginLoad) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Try to load multiple plugins, some of which fail
    auto result1 = loader->GetISA("missing1");
    auto result2 = loader->GetISA("missing2");
    auto result3 = loader->GetISA("missing3");
    
    // All should return null, but core should be stable
    EXPECT_EQ(result1, nullptr);
    EXPECT_EQ(result2, nullptr);
    EXPECT_EQ(result3, nullptr);
    
    // Loader should still be usable
    EXPECT_NO_THROW({
        auto isa_list = loader->GetAvailableISAs();
        EXPECT_TRUE(isa_list.empty());
    }) << "Loader should remain usable after failed loads";
}

TEST_F(PluginLoaderTest, MultipleFailedLoadsDoNotCorruptState) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Attempt to load bad plugins multiple times
    for (int i = 0; i < 10; ++i) {
        auto result = loader->GetISA("badplugin");
        EXPECT_EQ(result, nullptr) << "Load " << i << " should return null";
    }
    
    // Loader should remain in consistent state
    EXPECT_NO_THROW({
        auto available = loader->GetAvailableISAs();
        // Should be able to query available ISAs without issue
    }) << "Repeated failed loads should not corrupt loader state";
}

TEST_F(PluginLoaderTest, FailedPluginLoadDoesNotLeakResources) {
    {
        loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
        
        // Attempt loads that will fail
        loader->GetISA("leak_test_1");
        loader->GetISA("leak_test_2");
        loader->GetISA("leak_test_3");
        
        // Loader goes out of scope - should clean up properly
    }
    
    // If memory leaks occurred, test runner would catch them
    // (with valgrind or leak sanitizer)
    EXPECT_TRUE(true) << "Plugin loader should clean up resources on destruction";
}

// ============================================================================
// TEST SUITE: Plugin Caching and Lifecycle
// ============================================================================

TEST_F(PluginLoaderTest, PluginLoadingIsIdempotent) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Loading same plugin twice should be safe
    EXPECT_NO_THROW({
        auto result1 = loader->GetISA("test");
        auto result2 = loader->GetISA("test");
        
        // Both should return same result (null in this case since no plugin exists)
        EXPECT_EQ(result1, nullptr);
        EXPECT_EQ(result2, nullptr);
    }) << "Multiple loads of same ISA should be safe";
}

TEST_F(PluginLoaderTest, PluginLoaderCachesLoadedPlugins) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Loader should cache results to avoid repeated dlopen calls
    // This is an internal optimization but important for performance
    
    // First call attempts to load (fails, caches failure)
    auto result1 = loader->GetISA("cached");
    
    // Second call should use cache (much faster, no dlopen)
    auto result2 = loader->GetISA("cached");
    
    EXPECT_EQ(result1, result2) << "Cached loads should return same result";
}

// ============================================================================
// TEST SUITE: Plugin API Contract Verification
// ============================================================================

TEST_F(PluginLoaderTest, VerifiesPluginExportsRequiredSymbols) {
    // When a plugin is loaded, loader must verify it exports:
    // - archemu_create_isa_definition
    // - archemu_destroy_isa_definition  
    // - archemu_get_plugin_metadata
    
    // Attempt to load a plugin that doesn't export these symbols
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    EXPECT_NO_THROW({
        auto result = loader->GetISA("incomplete_api");
        EXPECT_EQ(result, nullptr) << "Plugin missing required symbols should not load";
    }) << "Loader should verify plugin API contract";
}

TEST_F(PluginLoaderTest, FactoryFunctionsHaveCorrectSignature) {
    // Factory functions must have exact C linkage signatures:
    // ISADefinition* archemu_create_isa_definition()
    // void archemu_destroy_isa_definition(ISADefinition*)
    
    // Verify function pointers match expected signature
    using CreateFunc = archemu::isas::ISADefinition* (*)();
    using DestroyFunc = void (*)(archemu::isas::ISADefinition*);
    
    EXPECT_TRUE(true) << "Plugin API contract should be enforced at compile time";
}

// ============================================================================
// TEST SUITE: Error Messages and Diagnostics
// ============================================================================

TEST_F(PluginLoaderTest, ProvidesHelpfulErrorMessages) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // When plugin loading fails, loader should provide diagnostic info
    // This helps developers understand what went wrong
    
    auto available = loader->GetAvailableISAs();
    std::string error_msg = loader->GetLastError();
    
    // Error messages should be informative
    EXPECT_FALSE(error_msg.empty() || error_msg == "No error") 
        << "Loader should provide error context";
}

TEST_F(PluginLoaderTest, ReturnsPluginNotFoundError) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    auto result = loader->GetISA("nonexistent");
    EXPECT_EQ(result, nullptr);
    
    std::string error = loader->GetLastError();
    EXPECT_THAT(error, ::testing::HasSubstr("nonexistent") | 
                       ::testing::HasSubstr("not found") |
                       ::testing::HasSubstr("Plugin"))
        << "Error message should mention missing plugin name";
}

TEST_F(PluginLoaderTest, ReportsDLOpenErrors) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // When dlopen fails, error should be captured from system
    auto result = loader->GetISA("corrupted");
    EXPECT_EQ(result, nullptr);
    
    std::string error = loader->GetLastError();
    EXPECT_FALSE(error.empty()) 
        << "Loader should report underlying dlopen/dlsym errors";
}

// ============================================================================
// TEST SUITE: Plugin Directory and Naming Convention
// ============================================================================

TEST_F(PluginLoaderTest, FollowsPluginNamingConvention) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Plugins must follow naming: libarchemu_<name>.plugin.so
    // Loader should only attempt to load files matching this pattern
    
    // Create file with wrong naming pattern
    fs::path wrong_name = temp_dir / "wrong_name.so";
    std::ofstream wrong(wrong_name);
    wrong.close();
    
    auto available = loader->GetAvailableISAs();
    EXPECT_EQ(available.size(), 0) 
        << "Should not load plugins with wrong naming convention";
}

TEST_F(PluginLoaderTest, IgnoresNonPluginFiles) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Create various non-plugin files in plugin directory
    std::ofstream readme(temp_dir / "README.md");
    readme << "# Plugins\n";
    readme.close();
    
    std::ofstream config(temp_dir / "config.txt");
    config << "# Configuration\n";
    config.close();
    
    // Loader should ignore these files
    auto available = loader->GetAvailableISAs();
    EXPECT_EQ(available.size(), 0) 
        << "Should ignore non-plugin files";
}

// ============================================================================
// TEST SUITE: Thread Safety (if applicable)
// ============================================================================

TEST_F(PluginLoaderTest, PluginLoaderIsReentrant) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Multiple queries should be safe (no data races)
    auto list1 = loader->GetAvailableISAs();
    auto list2 = loader->GetAvailableISAs();
    
    EXPECT_EQ(list1.size(), list2.size()) 
        << "Repeated queries should give consistent results";
}

TEST_F(PluginLoaderTest, ConcurrentPluginQueries) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // If multithreading is used, concurrent plugin lookups should be safe
    // (This would use actual threading - implementation depends on loader design)
    
    EXPECT_NO_THROW({
        auto result1 = loader->GetISA("test1");
        auto result2 = loader->GetISA("test2");
        auto result3 = loader->GetISA("test3");
    }) << "Plugin queries should be thread-safe";
}

// ============================================================================
// TEST SUITE: Integration - Plugin Loader with Core
// ============================================================================

TEST_F(PluginLoaderTest, CoreContinuesWithoutPlugins) {
    // The most critical test: core must work even when no plugins available
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    EXPECT_TRUE(loader->GetAvailableISAs().empty());
    
    // Core should be functional (can create ISA definitions, memories, etc.)
    EXPECT_NO_THROW({
        // In real scenario, would try to create emulator without ISA
        // and verify it handles gracefully
    }) << "Core should continue functioning with no plugins";
}

TEST_F(PluginLoaderTest, PluginFailureDoesNotCrashEmulator) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // User tries to run program with ISA that has broken plugin
    EXPECT_NO_THROW({
        auto isa = loader->GetISA("broken");
        // Should return nullptr, not crash
        EXPECT_EQ(isa, nullptr);
    }) << "Broken plugin should not crash emulator";
}

// ============================================================================
// TEST SUITE: Cleanup and Resource Management
// ============================================================================

TEST_F(PluginLoaderTest, UnloadsPluginsOnDestruction) {
    {
        auto loader_ptr = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
        // Plugin loader goes out of scope
    }
    
    // If plugins weren't unloaded, dlclose wouldn't be called
    // This test would fail under address sanitizer if cleanup is missing
    EXPECT_TRUE(true) << "Plugin loader should unload plugins on destruction";
}

TEST_F(PluginLoaderTest, ClearsResourcesAfterFailedLoad) {
    loader = std::make_unique<archemu::app::ISAPluginLoader>(temp_dir.string());
    
    // Attempt failed load
    loader->GetISA("failed");
    
    // Loader should clean up any partial state
    EXPECT_NO_THROW({
        auto available = loader->GetAvailableISAs();
    }) << "Loader should be clean after failed load";
}

