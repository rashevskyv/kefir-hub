#pragma once

// Values: source/app_version.cpp.in, filled in by CMake. They are strings in one .cpp and not
// compile definitions: a new version or commit then compiles that one file, not the whole project.
extern const char* const APP_VERSION;
extern const char* const APP_VERSION_HASH; // version and git commit
extern const char* const APP_USER_AGENT;
extern const char* const APP_ZIP_COMMENT; // comment of every zip the Hub writes
