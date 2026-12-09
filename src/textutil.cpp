// textutil.cpp

#include "textutil.h"

std::string trimText(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool base64Decode(const std::string& encoded, std::string& decoded) {
    static const std::string alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    decoded.clear();
    unsigned int buffer = 0;  // collects bits, 6 per character
    int bits = -8;            // how many bits beyond a full byte we hold

    for (char c : encoded) {
        if (c == '=') break;                                  // padding: the data is finished
        if (c == '\r' || c == '\n' || c == ' ') continue;     // ignore line breaks
        std::size_t position = alphabet.find(c);
        if (position == std::string::npos) return false;      // not a base64 character

        buffer = (buffer << 6) + static_cast<unsigned int>(position);
        bits += 6;
        if (bits >= 0) {                                      // a full byte is ready
            decoded.push_back(static_cast<char>((buffer >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return true;
}
