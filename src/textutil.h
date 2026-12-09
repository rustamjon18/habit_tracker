// textutil.h
// Small text helpers.

#ifndef TEXTUTIL_H
#define TEXTUTIL_H

#include <string>

// Removes spaces, tabs and line breaks from both ends of the text.
std::string trimText(const std::string& text);

// Turns base64 text back into raw bytes (used for reward photos).
// Returns false if the text is not valid base64.
bool base64Decode(const std::string& encoded, std::string& decoded);

#endif
