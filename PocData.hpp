#pragma once
#include <string>
#include <vector>
#include <map>
#include <QPointF>

enum class PocNodeType  { ENTRY_POINT, COMPUTER, SERVER, FIREWALL, PRINTER };
enum class PocOS        { WINDOWS, LINUX };
enum class PocConnType  { ETHERNET, WIFI, FIBER };
enum class PocFileType  {
    FOLDER, GENERIC, TEXT, EMAIL, PICTURE, MUSIC, VIDEO,
    CORE, ANTIVIRUS, SUPERVISOR, ARCHIVE, LOG
};

struct PocFileNode {
    std::string name;
    PocFileType type      = PocFileType::GENERIC;
    bool        isSensitive = false;
    int         grade       = 1;
    std::string avSub;                       // antivirus subtype (sentry, blocker…)
    std::vector<PocFileNode> children;       // non-empty only for FOLDER
};

struct PocEdge {
    int fromId, toId;
    PocConnType connType;
};

struct PocNode {
    int         id;
    PocNodeType type;
    std::string name;
    QPointF     position;
};

struct PocSystem {
    PocOS os;
    bool  bossVariant  = false; // FIREWALL: boss (1 SAV+few AV) vs minions (many AV)
    bool  faxVariant   = false; // PRINTER: all passive files become emails
    PocFileNode root;
    // counters filled during generation
    int coreCount       = 0;
    int sensitiveCount  = 0;
    int avCount         = 0;
    int supervisorCount = 0;
    int archiveCount    = 0;
    int passiveCount    = 0;
};

struct PocNetwork {
    std::vector<PocNode> nodes;
    std::vector<PocEdge> edges;
    std::map<int, PocSystem> systems;
};
