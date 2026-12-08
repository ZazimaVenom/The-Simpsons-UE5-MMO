#pragma once
#include "Misc/DateTime.h"

// A UTC epoch day is independent of the host's local time zone and DST.
// Only host code calls this. Clients get the issue number in their own snapshot.
namespace SpringfieldClock
{
inline int Day() { return int(FDateTime::UtcNow().ToUnixTimestamp()/86400); }
}
