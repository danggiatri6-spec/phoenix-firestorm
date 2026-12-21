#include "llviewerprecompiledheaders.h"
#include "inrealm_asset_loader.h"

#include "llcorehttputil.h"
#include "llimagepng.h"
#include "lluri.h"
#include "llviewercontrol.h"
#include <boost/json.hpp>
#include <openssl/evp.h>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>

namespace hybridworld::inrealm {

namespace {

constexpr size_t kMaxGrantBytes = 128u * 1024u * 1024u;
constexpr size_t kMaxPngBytes = 16u * 1024u * 1024u;
constexpr size_t kMaxWaterJsonBytes = 1024u * 1024u;
constexpr uint32_t kMaxLayerDimension = 4096u;

std::string normalizedHost(const std::string& value)
{
    std::string host = value;
    std::transform(host.begin(), host.end(), host.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    while (!host.empty() && host.back() == '.') host.pop_back();
    return host;
}

bool isPublicHttpsUrl(const std::string& value, std::string& out_host)
{
    try
    {
        LLURI uri(value);
        const std::string host = normalizedHost(uri.hostName());
        if (uri.scheme() != "https" || host.empty() ||
            !uri.userName().empty() || !uri.password().empty() ||
            host == "localhost" || host == "localhost.localdomain" ||
            host == "127.0.0.1" || host == "::1" || host == "0.0.0.0" ||
            host == "[::1]" || host.find(':') != std::string::npos ||
            std::all_of(host.begin(), host.end(), [](unsigned char ch) {
                return (std::isdigit(ch) || ch == '.') != 0;
            }))
        {
            return false;
        }
        out_host = host;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

bool isAllowedGrantHost(
    const std::string& grant_url,
    const std::string& trusted_api_base,
    const std::string& additional_allowed_hosts)
{
    std::string grant_host;
    if (!isPublicHttpsUrl(grant_url, grant_host)) return false;

    // The API origin is trusted by configuration and may serve assets directly.
    std::string api_host;
    if (isPublicHttpsUrl(trusted_api_base, api_host) && grant_host == api_host) return true;

    // Object-storage/CDN hosts must be explicitly configured. Exact host matching
    // avoids accidentally trusting attacker-controlled subdomains.
    std::istringstream hosts(additional_allowed_hosts);
    std::string entry;
    while (std::getline(hosts, entry, ','))
    {
        entry = normalizedHost(entry);
        while (!entry.empty() && std::isspace(static_cast<unsigned char>(entry.front()))) entry.erase(entry.begin());
        while (!entry.empty() && std::isspace(static_cast<unsigned char>(entry.back()))) entry.pop_back();
        if (!entry.empty() && entry == grant_host) return true;
    }
    return false;
}

bool computeSha256(const std::vector<uint8_t>& buf, std::string& out_hex)
{
    unsigned char digest[EVP_MAX_MD_SIZE] = {};
    unsigned int len = 0;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) return false;
    const bool ok = EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1 &&
        (buf.empty() || EVP_DigestUpdate(ctx, buf.data(), buf.size()) == 1) &&
        EVP_DigestFinal_ex(ctx, digest, &len) == 1;
    EVP_MD_CTX_free(ctx);
    if (!ok || len != 32) return false;

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (unsigned int i = 0; i < len; ++i) oss << std::setw(2) << static_cast<unsigned int>(digest[i]);
    out_hex = oss.str();
    return true;
}

bool validSha256(const std::string& value)
{
    return value.size() == 64 && std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isxdigit(c) != 0;
    });
}

} // namespace

bool InRealmAssetLoader::downloadAndVerifyGrant(
    const SignedAssetGrant& grant,
    const std::string& trusted_api_base,
    const std::string& additional_allowed_hosts,
    std::vector<uint8_t>& out_bytes,
    std::string& out_error)
{
    out_bytes.clear();
    if (!isAllowedGrantHost(grant.url, trusted_api_base, additional_allowed_hosts) ||
        !validSha256(grant.sha256))
    {
        out_error = "Asset grant must use a valid HTTPS URL and SHA-256 digest: " + grant.path;
        return false;
    }

    LLCore::HttpOptions::ptr_t options = std::make_shared<LLCore::HttpOptions>();
    options->setFollowRedirects(false);

    LLCore::HttpHeaders::ptr_t headers = std::make_shared<LLCore::HttpHeaders>();
    headers->append("Cache-Control", "no-store");

    LLCoreHttpUtil::HttpCoroutineAdapter::ptr_t adapter =
        std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("InRealmAssetFetch", LLCore::HttpRequest::DEFAULT_POLICY_ID);

    LLCore::HttpRequest::ptr_t http_request = std::make_shared<LLCore::HttpRequest>();
    LLSD result = adapter->getRawAndSuspend(http_request, grant.url, options, headers);
    LLSD http_results = result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS];
    LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(http_results);
    if (!status)
    {
        out_error = "HTTP fetch failed (" + status.toString() + ") for " + grant.path;
        return false;
    }

    const LLSD::Binary& bin = result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS_RAW].asBinary();
    if (bin.empty() || bin.size() > kMaxGrantBytes)
    {
        out_error = "Asset grant response is empty or exceeds the 128 MiB limit: " + grant.path;
        return false;
    }
    out_bytes.assign(bin.begin(), bin.end());

    std::string actual_sha256;
    if (!computeSha256(out_bytes, actual_sha256))
    {
        out_bytes.clear();
        out_error = "Unable to calculate SHA-256 for asset grant: " + grant.path;
        return false;
    }
    std::string expected_sha256 = grant.sha256;
    std::transform(expected_sha256.begin(), expected_sha256.end(), expected_sha256.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (CRYPTO_memcmp(actual_sha256.data(), expected_sha256.data(), actual_sha256.size()) != 0)
    {
        out_bytes.clear();
        out_error = "SHA-256 mismatch for " + grant.path;
        return false;
    }
    return true;
}

bool InRealmAssetLoader::decodeHeightmapPng(
    const std::vector<uint8_t>& png_bytes,
    uint32_t& out_width,
    uint32_t& out_height,
    std::vector<float>& out_normalized_heights,
    std::string& out_error)
{
    if (png_bytes.empty() || png_bytes.size() > kMaxPngBytes ||
        png_bytes.size() > static_cast<size_t>(std::numeric_limits<S32>::max()))
    {
        out_error = "Heightmap PNG is empty or exceeds the 16 MiB limit";
        return false;
    }
    LLPointer<LLImagePNG> png = new LLImagePNG();
    const S32 png_size = static_cast<S32>(png_bytes.size());
    U8* png_buf = png->allocateData(png_size);
    if (!png_buf || png_size <= 0)
    {
        out_error = "Failed to allocate PNG buffer";
        return false;
    }
    std::memcpy(png_buf, png_bytes.data(), static_cast<size_t>(png_size));
    if (!png->updateData())
    {
        out_error = "Invalid PNG header in heightmap";
        return false;
    }

    LLPointer<LLImageRaw> raw = new LLImageRaw();
    if (!png->decode(raw, 0.0f))
    {
        out_error = "Failed to decode heightmap PNG";
        return false;
    }

    out_width = raw->getWidth();
    out_height = raw->getHeight();
    const int components = raw->getComponents();
    const U8* src = raw->getData();
    if (out_width < 2 || out_height < 2 || out_width > kMaxLayerDimension ||
        out_height > kMaxLayerDimension || components < 1 || !src)
    {
        out_error = "Heightmap dimensions must be between 2x2 and 4096x4096";
        return false;
    }

    out_normalized_heights.resize(static_cast<size_t>(out_width) * out_height);
    for (uint32_t i = 0; i < out_width * out_height; ++i)
    {
        out_normalized_heights[i] = static_cast<float>(src[i * components]) / 255.0f;
    }
    return true;
}

bool InRealmAssetLoader::decodeSplatmapPng(
    const std::vector<uint8_t>& png_bytes,
    uint32_t expected_width,
    uint32_t expected_height,
    std::vector<std::array<float, 3>>& out_weights,
    std::string& out_error)
{
    if (png_bytes.empty() || png_bytes.size() > kMaxPngBytes ||
        png_bytes.size() > static_cast<size_t>(std::numeric_limits<S32>::max()))
    {
        out_error = "Splatmap PNG is empty or exceeds the 16 MiB limit";
        return false;
    }
    LLPointer<LLImagePNG> png = new LLImagePNG();
    const S32 png_size = static_cast<S32>(png_bytes.size());
    U8* png_buf = png->allocateData(png_size);
    if (!png_buf || png_size <= 0)
    {
        out_error = "Failed to allocate PNG buffer";
        return false;
    }
    std::memcpy(png_buf, png_bytes.data(), static_cast<size_t>(png_size));
    if (!png->updateData())
    {
        out_error = "Invalid PNG header in splatmap";
        return false;
    }

    LLPointer<LLImageRaw> raw = new LLImageRaw();
    if (!png->decode(raw, 0.0f))
    {
        out_error = "Failed to decode splatmap PNG";
        return false;
    }

    if (expected_width < 2 || expected_height < 2 || expected_width > kMaxLayerDimension ||
        expected_height > kMaxLayerDimension || raw->getWidth() != expected_width ||
        raw->getHeight() != expected_height || raw->getComponents() < 3)
    {
        out_error = "Splatmap must have RGB/RGBA channels matching heightmap dimensions";
        return false;
    }

    const int comps = raw->getComponents();
    const U8* src = raw->getData();
    const size_t count = static_cast<size_t>(expected_width) * expected_height;
    out_weights.resize(count);

    for (size_t i = 0; i < count; ++i)
    {
        float r = static_cast<float>(src[i * comps + 0]) / 255.0f; // Sand
        float g = static_cast<float>(src[i * comps + 1]) / 255.0f; // Grass
        float b = static_cast<float>(src[i * comps + 2]) / 255.0f; // Rock
        float sum = r + g + b;
        if (sum > 1e-5f)
        {
            out_weights[i] = {r / sum, g / sum, b / sum};
        }
        else
        {
            out_weights[i] = {0.0f, 1.0f, 0.0f};
        }
    }
    return true;
}

bool InRealmAssetLoader::parseWaterJson(
    const std::vector<uint8_t>& json_bytes,
    const std::string& scene_id,
    const std::array<float, 3>& anchor_pos,
    const std::array<float, 2>& default_size,
    WaterLayerSpec& out_water,
    std::string& out_error)
{
    try
    {
        if (json_bytes.empty() || json_bytes.size() > kMaxWaterJsonBytes)
        {
            out_error = "water.json is empty or exceeds the 1 MiB limit";
            return false;
        }
        std::string text(reinterpret_cast<const char*>(json_bytes.data()), json_bytes.size());
        boost::json::value parsed = boost::json::parse(text);
        if (!parsed.is_object())
        {
            out_error = "Invalid water.json: expected JSON object";
            return false;
        }
        const auto& doc = parsed.as_object();
        auto read_float = [](const boost::json::object& o, const char* key, float def) -> float {
            const auto* v = o.if_contains(key);
            if (!v) return def;
            if (v->is_double()) return static_cast<float>(v->as_double());
            if (v->is_int64()) return static_cast<float>(v->as_int64());
            if (v->is_uint64()) return static_cast<float>(v->as_uint64());
            return def;
        };
        auto to_float = [](const boost::json::value& v) -> float {
            if (v.is_double()) return static_cast<float>(v.as_double());
            if (v.is_int64()) return static_cast<float>(v.as_int64());
            if (v.is_uint64()) return static_cast<float>(v.as_uint64());
            return 0.0f;
        };

        out_water.scene_id = scene_id;
        out_water.anchor_position = anchor_pos;
        out_water.local_water_level_offset = read_float(doc, "localWaterLevelMeters", 0.0f);
        out_water.size_meters = default_size;

        if (const auto* sz = doc.if_contains("sizeMeters"); sz && sz->is_array() && sz->as_array().size() == 2)
        {
            const auto& arr = sz->as_array();
            out_water.size_meters = {to_float(arr[0]), to_float(arr[1])};
        }
        if (const auto* sc = doc.if_contains("shallowColor"); sc && sc->is_array() && sc->as_array().size() == 4)
        {
            const auto& arr = sc->as_array();
            for (int i = 0; i < 4; ++i) out_water.shallow_color[i] = to_float(arr[i]);
        }
        if (const auto* dc = doc.if_contains("deepColor"); dc && dc->is_array() && dc->as_array().size() == 4)
        {
            const auto& arr = dc->as_array();
            for (int i = 0; i < 4; ++i) out_water.deep_color[i] = to_float(arr[i]);
        }
        out_water.wave_amplitude = read_float(doc, "waveAmplitude", 0.12f);
        out_water.wave_frequency = read_float(doc, "waveFrequency", 1.4f);
        if (const auto* fd = doc.if_contains("flowDirection"); fd && fd->is_array() && fd->as_array().size() == 2)
        {
            const auto& arr = fd->as_array();
            out_water.flow_direction = {to_float(arr[0]), to_float(arr[1])};
        }
        return true;
    }
    catch (const std::exception& ex)
    {
        out_error = std::string("Invalid water.json: ") + ex.what();
        return false;
    }
}

} // namespace hybridworld::inrealm
