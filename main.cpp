#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <queue>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <curl/curl.h>

// RapidJSON (header-only)
#include "external_rapidjson/include/rapidjson/document.h"

using namespace std;

static void usage(const char* prog) {
    cerr << "Usage: " << prog << " \"Starting Node\" <depth>\n";
    cerr << "Example: " << prog << " \"Tom Hanks\" 2\n";
}

// Collect curl response into a std::string
static size_t write_cb(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    string* s = static_cast<string*>(userp);
    s->append(static_cast<char*>(contents), total);
    return total;
}

// URL-encode a node name (spaces, punctuation, etc.)
static string url_encode(CURL* curl, const string& s) {
    char* enc = curl_easy_escape(curl, s.c_str(), static_cast<int>(s.size()));
    if (!enc) return "";
    string out(enc);
    curl_free(enc);
    return out;
}

// Fetch neighbors via API: GET /neighbors/{node}
// API base per assignment: http://hollywood-graph-crawler.bridgesuncc.org/neighbors/  :contentReference[oaicite:10]{index=10}
static vector<string> get_neighbors(const string& node) {
    const string BASE = "http://hollywood-graph-crawler.bridgesuncc.org/neighbors/";

    CURL* curl = curl_easy_init();
    if (!curl) {
        throw runtime_error("curl_easy_init failed");
    }

    string encoded = url_encode(curl, node);
    if (encoded.empty()) {
        curl_easy_cleanup(curl);
        throw runtime_error("URL encoding failed");
    }

    string url = BASE + encoded;
    string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode rc = curl_easy_perform(curl);
    if (rc != CURLE_OK) {
        string msg = "curl_easy_perform failed: ";
        msg += curl_easy_strerror(rc);
        curl_easy_cleanup(curl);
        throw runtime_error(msg);
    }

    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (http_code != 200) {
        throw runtime_error("HTTP " + to_string(http_code) + " for node: " + node);
    }

    // Parse JSON: {"neighbors":[...],"node":"Tom_Hanks"} example in PDF :contentReference[oaicite:11]{index=11}
    rapidjson::Document d;
    d.Parse(response.c_str());
    if (d.HasParseError() || !d.IsObject()) {
        throw runtime_error("JSON parse error for node: " + node);
    }

    vector<string> neigh;
    if (d.HasMember("neighbors") && d["neighbors"].IsArray()) {
        for (auto& v : d["neighbors"].GetArray()) {
            if (v.IsString()) neigh.emplace_back(v.GetString());
        }
    }
    return neigh;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        usage(argv[0]);
        return 1;
    }

    string start = argv[1];
    int max_depth = atoi(argv[2]);
    if (max_depth < 0) {
        cerr << "Depth must be >= 0\n";
        return 1;
    }

    // BFS requirements: queue + visited + expand up to depth limit :contentReference[oaicite:12]{index=12}
    auto t0 = chrono::high_resolution_clock::now();

    queue<pair<string,int>> q;
    unordered_set<string> visited;

    q.push({start, 0});
    visited.insert(start);

    while (!q.empty()) {
        auto [node, depth] = q.front();
        q.pop();

        if (depth == max_depth) continue;

        vector<string> neigh = get_neighbors(node);
        for (const auto& n : neigh) {
            if (visited.insert(n).second) {
                q.push({n, depth + 1});
            }
        }
    }

    auto t1 = chrono::high_resolution_clock::now();
    double sec = chrono::duration<double>(t1 - t0).count();

    // Output: all visited nodes within depth :contentReference[oaicite:13]{index=13}
    // Print nodes to stdout (one per line) and timing to stderr (mergesort/nbody style)
    for (const auto& s : visited) {
        cout << s << "\n";
    }
    cerr << "TIME_SECONDS " << sec << "\n";

    return 0;
}
