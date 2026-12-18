// A small JSON reader for the update manifest: objects, arrays, strings, numbers, true, false and null. Input is capped and nesting is limited.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace vp::update {
struct Json {
    enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
    bool b = false;
    double num = 0;
    std::string str;
    std::vector<Json> arr;
    std::vector<std::pair<std::string, Json>> obj;
    const Json* get(const char* key) const;   // a member of an object, or null
};
bool parseJson(const std::string& text, Json& out);   // false on any error or trailing text
}
