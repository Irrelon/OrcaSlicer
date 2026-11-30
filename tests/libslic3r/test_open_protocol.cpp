#include <catch2/catch_test_macros.hpp>

#include "libslic3r/Utils.hpp"

using namespace Slic3r;

TEST_CASE("The fork's own URL scheme opens links", "[OpenProtocol]")
{
    CHECK(is_orca_open("orcaslicerirrelon://open?file=https%3A%2F%2Fexample.com%2Fa.3mf"));
    CHECK(is_supported_open_protocol("orcaslicerirrelon://open?file=https%3A%2F%2Fexample.com%2Fa.3mf"));
}

TEST_CASE("Stock links still parse and other schemes are refused", "[OpenProtocol]")
{
    CHECK(is_orca_open("orcaslicer://open?file=https%3A%2F%2Fexample.com%2Fa.3mf"));
    CHECK_FALSE(is_orca_open("orcaslicerirrelon://close"));
    CHECK_FALSE(is_orca_open("orcaslicerirrelonopen://open"));
    CHECK_FALSE(is_supported_open_protocol("https://example.com/a.3mf"));
}
