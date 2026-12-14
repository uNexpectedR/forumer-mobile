#pragma once

// Helpers shared by bridge.cpp (stateless calls) and session.cpp (the
// unlocked account). Not part of the bridge's public interface.

#include <nlohmann/json.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "forumer_core/bytes.h"
#include "forumer_core/post.h"

namespace forumer_bridge::detail {

std::string fail(const std::string& error, int status = 400);
std::string succeed(nlohmann::json body);

std::string b64(const std::vector<uint8_t>& bytes);
bool unb64(const std::string& text, std::vector<uint8_t>& out);
std::optional<forumer::Bytes> hexBytes(const nlohmann::json& value);

nlohmann::json postJson(const forumer::post::Post& p);
std::optional<forumer::post::Post> postFrom(const nlohmann::json& doc);

/// Calls that need the account session (session.cpp). nullopt when `op`
/// isn't one of them.
std::optional<std::string> sessionCall(const std::string& op, const nlohmann::json& req);

/// The phone's Logos Storage node (storage.cpp). nullopt when `op` isn't
/// one of its calls.
std::optional<std::string> storageCall(const std::string& op, const nlohmann::json& req);

}  // namespace forumer_bridge::detail
