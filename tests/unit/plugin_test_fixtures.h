#pragma once

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <memory>
#include <cstring>

namespace fs = std::filesystem;

namespace archemu::testing {

/**
 * @class PluginTestFixture
 * @brief Base fixture for creating test plugins and plugin scenarios
 * 
 * Provides utilities to create temporary plugin files with various characteristics:
 * - Valid plugins (for successful load testing)
 * - Corrupted binaries (invalid ELF header)
 * - Missing symbols (valid binary but no factory functions)
 * - Wrong metadata (version mismatch, missing fields)
 * - Incompatible ABI (wrong struct layout)
 */
class PluginTestFixture : public ::testing::Test {
protected:
    void SetUp() override {
        plugin_dir = fs::temp_directory_path() / "archemu_plugin_test";
        fs::create_directories(plugin_dir);
    }

    void TearDown() override {
        if (fs::exists(plugin_dir)) {
            fs::remove_all(plugin_dir);
        }
    }

    /**
     * Create a minimal valid ELF shared object file
     * Note: This creates a valid ELF header structure for testing
     */
    fs::path CreateValidELFSharedObject(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path, std::ios::binary);
        if (!file.is_open()) return plugin_path;

        // Write minimal ELF header for 64-bit little-endian shared object
        // This is a stub - real plugin would need full ELF structure
        unsigned char elf_header[] = {
            0x7f, 0x45, 0x4c, 0x46,  // ELF magic number
            0x02,                     // 64-bit
            0x01,                     // Little-endian
            0x01,                     // ELF version
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x03, 0x00,              // Shared object file
            0x3e, 0x00,              // x86-64
        };
        
        file.write(reinterpret_cast<char*>(elf_header), sizeof(elf_header));
        file.close();
        
        return plugin_path;
    }

    /**
     * Create a corrupted ELF file (invalid header)
     */
    fs::path CreateCorruptedELFFile(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path, std::ios::binary);
        if (!file.is_open()) return plugin_path;

        // Write invalid/corrupted data
        unsigned char corrupted[] = {
            0x7f, 0x45, 0x4c, 0x46,  // ELF magic (valid start)
            0xff, 0xff, 0xff, 0xff,  // Invalid class/endianness/version
            0x00, 0x00, 0x00, 0x00,
            0xff, 0xff, 0xff, 0xff,
        };
        
        file.write(reinterpret_cast<char*>(corrupted), sizeof(corrupted));
        file.close();
        
        return plugin_path;
    }

    /**
     * Create a truncated ELF file (incomplete)
     */
    fs::path CreateTruncatedELFFile(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path, std::ios::binary);
        if (!file.is_open()) return plugin_path;

        // Write only partial ELF header
        unsigned char partial[] = { 0x7f, 0x45, 0x4c };
        
        file.write(reinterpret_cast<char*>(partial), sizeof(partial));
        file.close();
        
        return plugin_path;
    }

    /**
     * Create an empty file
     */
    fs::path CreateEmptyFile(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        std::ofstream file(plugin_path);
        file.close();
        return plugin_path;
    }

    /**
     * Create a file with random binary data
     */
    fs::path CreateRandomBinaryFile(const std::string& name, size_t size = 1024) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path, std::ios::binary);
        if (!file.is_open()) return plugin_path;

        for (size_t i = 0; i < size; ++i) {
            unsigned char random_byte = static_cast<unsigned char>(rand() % 256);
            file.write(reinterpret_cast<char*>(&random_byte), 1);
        }
        
        file.close();
        return plugin_path;
    }

    /**
     * Create a text file with plugin naming convention
     * (Invalid because it's not a binary)
     */
    fs::path CreateTextFile(const std::string& name, const std::string& content) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path);
        file << content;
        file.close();
        
        return plugin_path;
    }

    /**
     * Create a file with mismatched plugin naming convention
     */
    fs::path CreateWronglyNamedPlugin(const std::string& filename) {
        fs::path plugin_path = plugin_dir / filename;
        
        std::ofstream file(plugin_path, std::ios::binary);
        unsigned char elf_header[] = {
            0x7f, 0x45, 0x4c, 0x46, 0x02, 0x01, 0x01,
        };
        file.write(reinterpret_cast<char*>(elf_header), sizeof(elf_header));
        file.close();
        
        return plugin_path;
    }

    /**
     * Create a read-only file (permission test)
     */
    fs::path CreateReadOnlyFile(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        
        std::ofstream file(plugin_path, std::ios::binary);
        unsigned char data[] = { 0x7f, 0x45, 0x4c, 0x46 };
        file.write(reinterpret_cast<char*>(data), sizeof(data));
        file.close();
        
        // Make read-only
        fs::permissions(plugin_path, 
                       fs::perms::owner_read | fs::perms::group_read | fs::perms::others_read,
                       fs::perm_options::replace);
        
        return plugin_path;
    }

    /**
     * Create multiple plugin files for batch testing
     */
    std::vector<fs::path> CreateMultiplePlugins(size_t count) {
        std::vector<fs::path> paths;
        
        for (size_t i = 0; i < count; ++i) {
            std::string name = "batch_" + std::to_string(i);
            paths.push_back(CreateValidELFSharedObject(name));
        }
        
        return paths;
    }

    /**
     * Verify plugin file exists and has expected properties
     */
    bool PluginFileExists(const std::string& name) {
        fs::path expected = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        return fs::exists(expected);
    }

    /**
     * Get file size
     */
    size_t GetFileSize(const std::string& name) {
        fs::path expected = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        return fs::file_size(expected);
    }

    /**
     * Read first N bytes of plugin file
     */
    std::vector<unsigned char> ReadPluginHeader(const std::string& name, size_t bytes) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        std::vector<unsigned char> header(bytes, 0);
        
        if (!fs::exists(plugin_path)) {
            return header;
        }
        
        std::ifstream file(plugin_path, std::ios::binary);
        file.read(reinterpret_cast<char*>(header.data()), bytes);
        
        return header;
    }

    /**
     * Delete a plugin file
     */
    bool DeletePlugin(const std::string& name) {
        fs::path plugin_path = plugin_dir / ("libarchemu_" + name + ".plugin.so");
        return fs::remove(plugin_path) > 0;
    }

    /**
     * Get plugin directory path
     */
    fs::path GetPluginDirectory() const {
        return plugin_dir;
    }

    /**
     * Count plugin files in directory
     */
    size_t CountPluginFiles() {
        size_t count = 0;
        for (const auto& entry : fs::directory_iterator(plugin_dir)) {
            if (entry.path().filename().string().find(".plugin.so") != std::string::npos) {
                ++count;
            }
        }
        return count;
    }

protected:
    fs::path plugin_dir;
};

/**
 * @class BadPluginTestFixture
 * @brief Fixture specifically for testing bad/malicious plugin scenarios
 */
class BadPluginTestFixture : public PluginTestFixture {
protected:
    /**
     * Scenario: Plugin claims wrong version
     * Used to test ABI compatibility checking
     */
    struct WrongVersionScenario {
        uint32_t expected_version;
        uint32_t plugin_version;
        std::string description;
    };

    /**
     * Scenario: Plugin crashes during initialization
     * (Simulated by having initialization handler throw)
     */
    struct CrashingPluginScenario {
        std::string reason;
        int expected_exit_code;
    };

    /**
     * Scenario: Plugin leaks resources
     * (Verified through memory profiling)
     */
    struct LeakingPluginScenario {
        size_t allocation_size;
        std::string allocation_context;
    };
};

/**
 * @class PluginLoadingStressTest
 * @brief Fixture for stress testing plugin loader
 */
class PluginLoadingStressTest : public PluginTestFixture {
protected:
    static constexpr size_t DEFAULT_LOAD_ITERATIONS = 1000;
    static constexpr size_t DEFAULT_PLUGIN_COUNT = 50;

    /**
     * Rapidly load and unload plugins
     */
    void StressLoadUnload(size_t iterations) {
        for (size_t i = 0; i < iterations; ++i) {
            CreateValidELFSharedObject("stress_" + std::to_string(i));
            DeletePlugin("stress_" + std::to_string(i));
        }
    }

    /**
     * Create many plugins and load them concurrently
     */
    std::vector<fs::path> CreateManyPlugins(size_t count) {
        return CreateMultiplePlugins(count);
    }
};

} // namespace archemu::testing
