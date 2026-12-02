// Test the production container codec, not a second implementation. Synthetic
// EEPROM/state bytes only: no ROM, live device, real save or CPU execution.
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdio>
#include "core/pokewalker/peripherals/m95512/m95512.h"
#include "production-codec.h"

namespace
{
unsigned checks = 0;
void Check(bool ok, const char* message)
{
    ++checks;
    if (!ok) throw std::runtime_error(message);
}
}
int main()
{
    const auto path = std::filesystem::current_path() / "synthetic-codec-test.pwsav";
    try
    {
        Check(!std::filesystem::exists(path), "refusing to overwrite an existing file");
        Check(std::endian::native == std::endian::little, "existing PWSAV format requires little-endian");
        Check(sizeof(uint64_t) == 8 && sizeof(bool) == 1, "unexpected platform data layout");
        Check(PwsavPathForSavePath("device.sav").filename() == "device.pwsav", "save companion name");
        Check(PwsavPathForSavePath("device.pwsav").filename() == "device.pwsav", "PWSAV path changed");
        EepromBuffer eeprom{};
        for (size_t i = 0; i < eeprom.size(); ++i) eeprom[i] = uint8_t(i * 17 + 3);
        Check(eeprom.size() == 65536, "EEPROM size changed");
        std::ostringstream stream(std::ios::out | std::ios::binary);
        stream.write(PWSAV_MAGIC.data(), PWSAV_MAGIC.size());
        WritePwsavChunk(stream, PWSAV_CHUNK_EEPROM, eeprom.data(), eeprom.size());
        WritePwsavChunk(stream, PWSAV_CHUNK_RTC, std::string("RTC\0metadata", 12));
        WritePwsavChunk(stream, PWSAV_CHUNK_STATE, std::string("PWSTAT06-state"));
        const auto bytes = stream.str();
        Check(bytes.substr(0, 12) == "PWSAV001EEP1", "Windows-compatible magic/chunk header");
        const std::array<unsigned char, 8> size{0, 0, 1, 0, 0, 0, 0, 0};
        Check(std::equal(size.begin(), size.end(), bytes.begin() + 12,
                         [](unsigned char a, char b) { return a == static_cast<unsigned char>(b); }),
              "chunk length is not Windows-compatible little-endian uint64");
        { std::ofstream file(path, std::ios::binary); file.write(bytes.data(), bytes.size()); }
        PwsavData parsed;
        Check(ReadPwsavFile(path, parsed), "container could not be loaded");
        Check(parsed.has_eeprom && parsed.eeprom == eeprom, "EEPROM changed");
        Check(parsed.has_rtc && std::string(parsed.rtc.begin(), parsed.rtc.end()) == std::string("RTC\0metadata", 12), "RTC changed");
        Check(parsed.has_state && std::string(parsed.state.begin(), parsed.state.end()) == "PWSTAT06-state", "state changed");
        { std::ofstream file(path, std::ios::binary); file.write(bytes.data(), 30); }
        PwsavData truncated;
        Check(!ReadPwsavFile(path, truncated), "truncated PWSAV accepted");
        { std::ofstream file(path, std::ios::binary); file.write(reinterpret_cast<const char*>(eeprom.data()), eeprom.size()); }
        PwsavData raw;
        Check(!ReadPwsavFile(path, raw), "raw EEPROM mistaken for PWSAV snapshot");
        std::filesystem::remove(path);
        std::printf("PASS %u production PWSAV format/roundtrip/RTC/state/malformed checks\n", checks);
        return 0;
    }
    catch (const std::exception& e)
    {
        // Never remove a pre-existing user file on an early failure.
        std::fprintf(stderr, "FAIL %s\n", e.what());
        return 1;
    }
}
