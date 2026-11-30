#ifndef slic3r_ReleaseCheck_hpp_
#define slic3r_ReleaseCheck_hpp_

#include <string>

namespace Slic3r {

enum class ReleaseCheckOutcome {
    NewerRelease, // The latest release has a higher version than the running build.
    UpToDate,     // The latest release is the running version or an older one.
    NoReleases,   // The repository has no published release yet (GitHub answers 404).
    Unusable,     // A failed request, or a reply that holds no readable release tag.
};

struct LatestRelease
{
    std::string version; // The release tag without its leading "v".
    std::string url;     // The release's page.
    std::string description;
};

struct ReleaseCheckResult
{
    ReleaseCheckOutcome outcome = ReleaseCheckOutcome::Unusable;
    LatestRelease       release; // Filled only for NewerRelease.
};

// Judges the reply of GitHub's "latest release" endpoint against the running version.
// Release tags are semantic versions, with or without a leading "v".
ReleaseCheckResult check_latest_release(const std::string &current_version, unsigned http_status, const std::string &body);

} // namespace Slic3r

#endif // slic3r_ReleaseCheck_hpp_
