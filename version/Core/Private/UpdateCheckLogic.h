#pragma once

// The part of the update check that needs neither the game nor Windows, so tests/UpdateCheckTests.cpp can run it alone.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>

#include "json.hpp"

namespace API::UpdateCheck
{
	// A fork build label such as 3.56-bb.3: the AseApi version, the line (bb: Aquatica, pa: pre-Aquatica), the build
	struct Version
	{
		int major{0};
		int minor{0};
		std::string line;
		int build{0};
	};

	// Accepts exactly <number>.<number>-<letters>.<number>. Everything shown to the owner is built from the result,
	// so nothing else a reply contains can reach the log or Discord.
	inline std::optional<Version> ParseVersion(std::string_view text)
	{
		const auto number = [&text](int& value)
		{
			size_t length = 0;
			value = 0;
			while (length < text.size() && text[length] >= '0' && text[length] <= '9')
			{
				if (length == 6)
					return false;
				value = value * 10 + (text[length++] - '0');
			}
			text.remove_prefix(length);
			return length > 0;
		};
		const auto skip = [&text](char expected)
		{
			if (text.empty() || text.front() != expected)
				return false;
			text.remove_prefix(1);
			return true;
		};

		Version version;
		if (!number(version.major) || !skip('.') || !number(version.minor) || !skip('-'))
			return std::nullopt;

		while (!text.empty() && text.front() >= 'a' && text.front() <= 'z' && version.line.size() < 8)
		{
			version.line += text.front();
			text.remove_prefix(1);
		}

		if (version.line.empty() || !skip('.') || !number(version.build) || !text.empty())
			return std::nullopt;

		return version;
	}

	// Reads the version from GitHub's description of the latest release
	inline std::optional<Version> ParseLatestRelease(const std::string& body)
	{
		const auto release = nlohmann::json::parse(body, nullptr, false);
		if (!release.is_object())
			return std::nullopt;

		const auto tag = release.find("tag_name");
		if (tag == release.end() || !tag->is_string())
			return std::nullopt;

		const auto& name = tag->get_ref<const std::string&>();
		if (name.empty() || name.front() != 'v')
			return std::nullopt;

		return ParseVersion(std::string_view(name).substr(1));
	}

	// Only releases of the same line count: an Aquatica build is no update for a pre-Aquatica server
	inline bool IsNewer(const Version& release, const Version& installed)
	{
		return release.line == installed.line
			&& std::tie(release.major, release.minor, release.build)
			> std::tie(installed.major, installed.minor, installed.build);
	}

	inline std::string ToString(const Version& version)
	{
		return std::to_string(version.major) + "." + std::to_string(version.minor) + "-" + version.line + "."
			+ std::to_string(version.build);
	}

	inline std::string Notice(const Version& release, const std::string& installed, const std::string& repository)
	{
		const std::string label = ToString(release);
		return "AseApi " + label + " is available, this server runs " + installed + " - https://github.com/" + repository
			+ "/releases/tag/v" + label;
	}

	inline std::string DiscordMessage(const std::string& notice)
	{
		return nlohmann::json{{"content", notice}}.dump();
	}
} // namespace API::UpdateCheck
