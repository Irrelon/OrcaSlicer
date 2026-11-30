#include "ReleaseCheck.hpp"

#include "Semver.hpp"

#include <boost/log/trivial.hpp>
#include <boost/optional/optional.hpp>
#include "nlohmann/json.hpp"

namespace Slic3r {

namespace {

boost::optional<Semver> parse_release_tag(std::string tag)
{
    if (!tag.empty() && tag.front() == 'v')
        tag.erase(0, 1);
    return Semver::parse(tag);
}

// GitHub sends null for a release without a description.
std::string string_field(const nlohmann::json &object, const char *key)
{
    const auto it = object.find(key);
    return it != object.end() && it->is_string() ? it->get<std::string>() : std::string();
}

ReleaseCheckResult unusable(const std::string &reason)
{
    BOOST_LOG_TRIVIAL(warning) << "Version check: " << reason;
    return {};
}

} // namespace

ReleaseCheckResult check_latest_release(const std::string &current_version, unsigned http_status, const std::string &body)
{
    if (http_status == 404) {
        BOOST_LOG_TRIVIAL(info) << "Version check: the repository has no releases yet";
        return {ReleaseCheckOutcome::NoReleases, {}};
    }
    if (http_status != 200)
        return unusable("HTTP status " + std::to_string(http_status));

    const auto current = Semver::parse(current_version);
    if (!current)
        return unusable("the running version `" + current_version + "` is not a semantic version");

    const nlohmann::json reply = nlohmann::json::parse(body, nullptr, false);
    if (!reply.is_object() || !reply.contains("tag_name") || !reply["tag_name"].is_string())
        return unusable("the reply has no release tag");

    const std::string tag    = reply["tag_name"].get<std::string>();
    const auto        latest = parse_release_tag(tag);
    if (!latest)
        return unusable("the release tag `" + tag + "` is not a semantic version");

    if (*latest <= *current)
        return {ReleaseCheckOutcome::UpToDate, {}};

    LatestRelease release;
    release.version     = latest->to_string_sf();
    release.url         = string_field(reply, "html_url");
    release.description = string_field(reply, "body");
    return {ReleaseCheckOutcome::NewerRelease, release};
}

} // namespace Slic3r
