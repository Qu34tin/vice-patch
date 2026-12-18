#include "version.h"
#include <cctype>
#include <vector>

namespace vp::update {
namespace {
struct Ver { long n[3]; std::string pre; };

bool parse(const std::string& s, Ver& v) {
    size_t i = !s.empty() && (s[0] == 'v' || s[0] == 'V') ? 1 : 0;
    for (int k = 0; k < 3; k++) {
        long x = 0;
        int digits = 0;
        for (; i < s.size() && isdigit((unsigned char)s[i]); i++, digits++) x = x * 10 + (s[i] - '0');
        if (!digits || digits > 9) return false;
        v.n[k] = x;
        if (k < 2 && (i >= s.size() || s[i++] != '.')) return false;
    }
    if (i == s.size()) return true;
    if (s[i] != '-' || i + 1 == s.size()) return false;
    v.pre = s.substr(i + 1);
    return true;
}

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> parts;
    size_t from = 0;
    for (size_t at; (at = s.find('.', from)) != std::string::npos; from = at + 1) parts.push_back(s.substr(from, at - from));
    parts.push_back(s.substr(from));
    return parts;
}

bool numeric(const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos; }

// -1, 0 or 1 by semver: the numbers first, then a release outranks its prereleases, whose dotted parts compare one by one.
int compare(const Ver& a, const Ver& b) {
    for (int k = 0; k < 3; k++)
        if (a.n[k] != b.n[k]) return a.n[k] < b.n[k] ? -1 : 1;
    if (a.pre.empty() || b.pre.empty()) return a.pre.empty() == b.pre.empty() ? 0 : a.pre.empty() ? 1 : -1;
    auto pa = split(a.pre), pb = split(b.pre);
    for (size_t i = 0; i < pa.size() && i < pb.size(); i++) {
        if (pa[i] == pb[i]) continue;
        bool na = numeric(pa[i]), nb = numeric(pb[i]);
        if (na && nb) {
            if (pa[i].size() != pb[i].size()) return pa[i].size() < pb[i].size() ? -1 : 1;   // no leading zeros, so longer is bigger
            return pa[i] < pb[i] ? -1 : 1;
        }
        if (na != nb) return na ? -1 : 1;
        return pa[i] < pb[i] ? -1 : 1;
    }
    return pa.size() == pb.size() ? 0 : pa.size() < pb.size() ? -1 : 1;
}
}  // namespace

bool validVersion(const std::string& v) { Ver x; return parse(v, x); }

bool isNewer(const std::string& candidate, const std::string& installed) {
    Ver a, b;
    return parse(candidate, a) && parse(installed, b) && compare(a, b) > 0;
}
}  // namespace vp::update
