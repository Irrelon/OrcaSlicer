#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "libslic3r/AppConfig.hpp"
#include "libslic3r/ReleaseCheck.hpp"

#include <string>

using namespace Slic3r;

namespace {

const std::string running_version = "2.6.0-irrelon.2";

std::string release_body(const std::string &tag)
{
    return R"({"tag_name": ")" + tag + R"(", "html_url": "https://github.com/Irrelon/OrcaSlicer/releases/tag/)" + tag +
           R"(", "body": "What changed", "prerelease": false})";
}

} // namespace

TEST_CASE("A release with a higher tag is reported as newer, with its page and notes", "[ReleaseCheck]")
{
    const auto tag = GENERATE(as<std::string>{}, "v2.6.0-irrelon.3", "2.6.0-irrelon.3", "v2.6.1-irrelon.1", "v2.7.0-irrelon.1");
    INFO(tag);

    const ReleaseCheckResult result = check_latest_release(running_version, 200, release_body(tag));

    REQUIRE(result.outcome == ReleaseCheckOutcome::NewerRelease);
    CHECK(result.release.version == tag.substr(tag.front() == 'v' ? 1 : 0));
    CHECK(result.release.url == "https://github.com/Irrelon/OrcaSlicer/releases/tag/" + tag);
    CHECK(result.release.description == "What changed");
}

TEST_CASE("A release with the running version's tag is up to date", "[ReleaseCheck]")
{
    CHECK(check_latest_release(running_version, 200, release_body("v2.6.0-irrelon.2")).outcome == ReleaseCheckOutcome::UpToDate);
}

TEST_CASE("A release with a lower tag is up to date", "[ReleaseCheck]")
{
    const auto tag = GENERATE(as<std::string>{}, "v2.6.0-irrelon.1", "v2.5.9-irrelon.9");
    INFO(tag);
    CHECK(check_latest_release(running_version, 200, release_body(tag)).outcome == ReleaseCheckOutcome::UpToDate);
}

TEST_CASE("A fork release number compares as a number, not as text", "[ReleaseCheck]")
{
    CHECK(check_latest_release("2.6.0-irrelon.9", 200, release_body("v2.6.0-irrelon.10")).outcome == ReleaseCheckOutcome::NewerRelease);
}

TEST_CASE("A reply without a readable release tag is unusable", "[ReleaseCheck]")
{
    const auto body = GENERATE(as<std::string>{},
                               release_body("not-a-version"),
                               release_body("v2.6"),
                               release_body(""),
                               R"({"tag_name": 7})",
                               R"({"name": "no tag"})",
                               R"([])",
                               "<html>not json</html>",
                               "");
    INFO(body);
    CHECK(check_latest_release(running_version, 200, body).outcome == ReleaseCheckOutcome::Unusable);
}

TEST_CASE("A release without notes still reports as newer", "[ReleaseCheck]")
{
    const ReleaseCheckResult result = check_latest_release(running_version, 200, R"({"tag_name": "v2.6.0-irrelon.3", "body": null})");

    REQUIRE(result.outcome == ReleaseCheckOutcome::NewerRelease);
    CHECK(result.release.description.empty());
}

TEST_CASE("A repository without releases (HTTP 404) is reported as having none", "[ReleaseCheck]")
{
    CHECK(check_latest_release(running_version, 404, R"({"message": "Not Found"})").outcome == ReleaseCheckOutcome::NoReleases);
    CHECK(check_latest_release(running_version, 404, "").outcome == ReleaseCheckOutcome::NoReleases);
}

TEST_CASE("Other HTTP failures are unusable, even with a newer tag in the body", "[ReleaseCheck]")
{
    const unsigned status = GENERATE(0u, 403u, 500u);
    INFO(status);
    CHECK(check_latest_release(running_version, status, release_body("v9.0.0-irrelon.1")).outcome == ReleaseCheckOutcome::Unusable);
}

TEST_CASE("A running version that is not a semantic version is unusable", "[ReleaseCheck]")
{
    CHECK(check_latest_release("garbage", 200, release_body("v2.6.0-irrelon.3")).outcome == ReleaseCheckOutcome::Unusable);
}

TEST_CASE("The version check asks the fork's GitHub releases, not orcaslicer.com", "[ReleaseCheck][AppConfig]")
{
    AppConfig config;
    CHECK(config.version_check_url() == "https://api.github.com/repos/Irrelon/OrcaSlicer/releases/latest");
}
