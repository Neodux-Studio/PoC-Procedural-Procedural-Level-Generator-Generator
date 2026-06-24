#pragma once
#include "PocData.hpp"
#include <random>

// Parameters that drive both network topology and per-system content.
// Varying these alone yields very different outputs from the same inner generator —
// this is the "procedural procedural" property from the paper.
struct GenParams {
    int   nodeCount         = 6;    // total nodes, 3-12
    float connectionDensity = 0.3f; // extra edges on top of spanning tree (0-1)
    float difficulty        = 0.5f; // AV/supervisor density per system (0-1)
    float reward            = 0.5f; // archive / sensitive file density (0-1)
    float environment       = 0.5f; // passive file density (0-1)
    unsigned int seed       = 0;    // 0 = random seed
};

class PocGenerator {
public:
    PocNetwork generate(const GenParams& p);

private:
    // Inner generator agent: places files in the system tree.
    // Directly maps to the paper's GAgent parameters:
    //   startPath  ↔ position (starting folder)
    //   radius     ↔ spawn radius (depth spread)
    //   tokens     ↔ tokens (resources / number of placements)
    //   spreadProb ↔ move style + period (how eagerly to go deeper)
    //   fileType   ↔ action type (what tile/file to place)
    struct FileAgent {
        std::string startPath;    // "" = root, "Windows/System32", "home/user", …
        int   radius     = 1;
        int   tokens     = 1;
        PocFileType fileType = PocFileType::GENERIC;
        bool  isSensitive = false;
        std::string avSub;
        int   grade      = 1;
        float spreadProb = 0.5f;
    };

    std::mt19937 m_rng;

    void buildTopology(PocNetwork& net, const GenParams& p);
    void layoutNodes  (PocNetwork& net);
    PocSystem buildSystem(PocNodeType nodeType, const GenParams& p);
    PocFileNode buildWindowsSkeleton(const std::string& user);
    PocFileNode buildLinuxSkeleton  (const std::string& user);

    // Execute an agent: walk from startPath, spread randomly up to radius, place files.
    void runAgent(PocFileNode& root, const FileAgent& ag, int& idCounter);

    PocFileNode* findFolder(PocFileNode& root, const std::string& path);

    std::string makeName(PocFileType type, const std::string& avSub, int grade, int id);
    std::string rndWord();

    int  rndInt (int lo, int hi); // inclusive
    bool rndBool(float prob);

    static const std::vector<std::string> s_words;
    static const std::vector<std::string> s_avTypes;
    static const std::vector<std::string> s_emailTopics;
    static const std::vector<std::string> s_usernames;
    static const std::vector<std::string> s_serverPurpose;
};
