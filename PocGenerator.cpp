#include "PocGenerator.hpp"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <sstream>

// ── Word pools ────────────────────────────────────────────────────────────────

const std::vector<std::string> PocGenerator::s_words = {
    "alpha","beta","cache","data","exec","flux","ghost","hash","index","journal",
    "kernel","loop","matrix","node","orbit","proxy","queue","relay","signal","token",
    "update","vector","watch","xenon","yield","zero","archive","backup","config","delta",
    "engine","filter","gamma","host","image","link","module","nexus","output","patch",
    "query","report","shell","trace","unity","valid","worker","xray","loader","cipher",
    "daemon","fragment","guard","handler","invoke","logger","macro","packet","router","sector"
};

const std::vector<std::string> PocGenerator::s_avTypes = {
    "sentry","blocker","magnet","locker","trap","paladin","regulator","savior",
    "shield","tunnel","angel","urgency","manager","controller","smoke","drill",
    "hunter","jurist","inquisitor","general"
};

const std::vector<std::string> PocGenerator::s_emailTopics = {
    "meeting","invoice","report","update","alert","notice","request",
    "proposal","contract","schedule","reminder","info","review","order"
};

const std::vector<std::string> PocGenerator::s_usernames = {
    "alice","bob","charlie","david","emma","frank","grace","henry","iris","jack"
};

const std::vector<std::string> PocGenerator::s_serverPurpose = {
    "DB","WEB","MAIL","FILES","BACKUP","APP","PROXY","AUTH","LOG","API"
};

// ── Helpers ───────────────────────────────────────────────────────────────────

int PocGenerator::rndInt(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(m_rng);
}

bool PocGenerator::rndBool(float prob) {
    return std::uniform_real_distribution<float>(0.f, 1.f)(m_rng) < prob;
}

std::string PocGenerator::rndWord() {
    return s_words[rndInt(0, (int)s_words.size()-1)];
}

std::string PocGenerator::makeName(PocFileType type, const std::string& avSub, int grade, int id) {
    auto twoDigit = [](int n) -> std::string {
        return (n < 10 ? "0" : "") + std::to_string(n);
    };
    std::string date = twoDigit(rndInt(1,28)) + twoDigit(rndInt(1,12)) + "2025";

    switch (type) {
    case PocFileType::CORE:       return "CORE_" + twoDigit(id) + ".sys";
    case PocFileType::ANTIVIRUS:  return avSub + "_" + std::to_string(grade) + "_" + twoDigit(id) + ".av";
    case PocFileType::SUPERVISOR: return "supervisor_" + twoDigit(id) + ".sv";
    case PocFileType::ARCHIVE:    return rndWord() + ".zip";
    case PocFileType::TEXT:       return rndWord() + (rndBool(0.4f) ? "_" + rndWord() : "") + ".txt";
    case PocFileType::EMAIL:      return s_emailTopics[rndInt(0,(int)s_emailTopics.size()-1)] + "_" + date + ".eml";
    case PocFileType::PICTURE:    return rndWord() + ".png";
    case PocFileType::MUSIC:      return rndWord() + ".mp3";
    case PocFileType::VIDEO:      return rndWord() + ".mp4";
    case PocFileType::LOG:        return date + ".log";
    case PocFileType::GENERIC:
    default:                      return rndWord() + (rndBool(0.35f) ? rndWord() : "");
    }
}

// ── Folder navigation ─────────────────────────────────────────────────────────
// Walks the path string (e.g. "Windows/System32") and returns a pointer to the
// deepest folder, or the root if anything is missing.

PocFileNode* PocGenerator::findFolder(PocFileNode& root, const std::string& path) {
    if (path.empty()) return &root;

    PocFileNode* cur = &root;
    std::istringstream ss(path);
    std::string part;
    while (std::getline(ss, part, '/')) {
        if (part.empty()) continue;
        bool found = false;
        for (auto& child : cur->children) {
            if (child.type == PocFileType::FOLDER && child.name == part) {
                cur = &child;
                found = true;
                break;
            }
        }
        if (!found) return cur; // best-effort: stop where we can
    }
    return cur;
}

// ── Agent execution ───────────────────────────────────────────────────────────
// Each call to runAgent embodies one "GAgent" from the paper:
//   it spawns at startPath, performs a random walk of at most `radius` steps
//   (each step moves into a random child folder with probability spreadProb),
//   and places one file at the reached location — repeated `tokens` times.

void PocGenerator::runAgent(PocFileNode& root, const FileAgent& ag, int& idCounter) {
    PocFileNode* startFolder = findFolder(root, ag.startPath);

    for (int t = 0; t < ag.tokens; ++t) {
        // Random walk from start
        PocFileNode* cur = startFolder;
        for (int d = 0; d < ag.radius; ++d) {
            if (!rndBool(ag.spreadProb)) break;
            // Collect folder children of cur
            std::vector<int> folderIdxs;
            for (int i = 0; i < (int)cur->children.size(); ++i)
                if (cur->children[i].type == PocFileType::FOLDER)
                    folderIdxs.push_back(i);
            if (folderIdxs.empty()) break;
            int idx = folderIdxs[rndInt(0, (int)folderIdxs.size()-1)];
            cur = &cur->children[idx];
        }

        // Place file at cur
        PocFileNode file;
        file.type        = ag.fileType;
        file.isSensitive = ag.isSensitive;
        file.grade       = ag.grade;
        file.avSub       = ag.avSub;
        file.name        = makeName(ag.fileType, ag.avSub, ag.grade, idCounter++);
        cur->children.push_back(std::move(file));
    }
}

// ── OS skeletons ──────────────────────────────────────────────────────────────
// Builds the static folder tree BEFORE agents run. Agents only add files (not
// folders) so pointer stability after the initial construction is guaranteed.

static PocFileNode makeFolder(const std::string& name) {
    PocFileNode f;
    f.name = name;
    f.type = PocFileType::FOLDER;
    return f;
}

PocFileNode PocGenerator::buildWindowsSkeleton(const std::string& user) {
    PocFileNode root = makeFolder("C:");

    // Windows/
    PocFileNode win = makeFolder("Windows");
    win.children.push_back(makeFolder("System32"));
    win.children.push_back(makeFolder("Temp"));
    root.children.push_back(std::move(win));

    // Users/user/…
    PocFileNode userDir = makeFolder(user);
    userDir.children.push_back(makeFolder("Desktop"));
    userDir.children.push_back(makeFolder("Documents"));
    userDir.children.push_back(makeFolder("Downloads"));
    PocFileNode appData = makeFolder("AppData");
    appData.children.push_back(makeFolder("Roaming"));
    userDir.children.push_back(std::move(appData));

    PocFileNode users = makeFolder("Users");
    users.children.push_back(std::move(userDir));
    root.children.push_back(std::move(users));

    // Program Files/
    root.children.push_back(makeFolder("Program Files"));
    // ProgramData/
    root.children.push_back(makeFolder("ProgramData"));

    return root;
}

PocFileNode PocGenerator::buildLinuxSkeleton(const std::string& user) {
    PocFileNode root = makeFolder("/");

    // etc/
    PocFileNode etc = makeFolder("etc");
    etc.children.push_back(makeFolder("ssh"));
    etc.children.push_back(makeFolder("cron.d"));
    root.children.push_back(std::move(etc));

    // home/user/…
    PocFileNode homeUser = makeFolder(user);
    homeUser.children.push_back(makeFolder("Documents"));
    homeUser.children.push_back(makeFolder(".config"));
    PocFileNode home = makeFolder("home");
    home.children.push_back(std::move(homeUser));
    root.children.push_back(std::move(home));

    // var/log/
    PocFileNode var = makeFolder("var");
    var.children.push_back(makeFolder("log"));
    root.children.push_back(std::move(var));

    // usr/bin + usr/lib
    PocFileNode usr = makeFolder("usr");
    usr.children.push_back(makeFolder("bin"));
    usr.children.push_back(makeFolder("lib"));
    root.children.push_back(std::move(usr));

    root.children.push_back(makeFolder("tmp"));
    root.children.push_back(makeFolder("opt"));

    return root;
}

// ── System builder ────────────────────────────────────────────────────────────

PocSystem PocGenerator::buildSystem(PocNodeType nodeType, const GenParams& p) {
    const float d = p.difficulty;
    const float r = p.reward;
    const float e = p.environment;

    PocSystem sys;

    // Choose OS / variant
    switch (nodeType) {
    case PocNodeType::SERVER:
        sys.os = PocOS::LINUX;
        break;
    case PocNodeType::FIREWALL:
        sys.os          = PocOS::LINUX;
        sys.bossVariant = rndBool(0.35f);
        break;
    case PocNodeType::PRINTER:
        sys.os         = PocOS::LINUX;
        sys.faxVariant = rndBool(0.3f);
        break;
    default: // COMPUTER, ENTRY_POINT
        sys.os = rndBool(0.45f) ? PocOS::LINUX : PocOS::WINDOWS;
        break;
    }

    const std::string user = s_usernames[rndInt(0, (int)s_usernames.size()-1)];
    const bool isLinux     = (sys.os == PocOS::LINUX);

    sys.root = isLinux ? buildLinuxSkeleton(user) : buildWindowsSkeleton(user);

    int idCounter = 1;

    // --- Agent definitions ---

    // 1. CORE files: always at least 1; placed in system folders
    {
        int count = 1 + (int)(d * 2.0f); // 1-3
        sys.coreCount = count;
        FileAgent ag;
        ag.startPath = isLinux ? "etc" : "Windows/System32";
        ag.radius    = 1;
        ag.tokens    = count;
        ag.fileType  = PocFileType::CORE;
        ag.spreadProb = 0.3f;
        runAgent(sys.root, ag, idCounter);
    }

    // 2. SENSITIVE files: at least 1; placed in user folder
    {
        int count = 1 + (int)(r * 3.0f); // 1-4
        sys.sensitiveCount = count;
        std::string start = isLinux
            ? ("home/" + user + "/Documents")
            : ("Users/" + user + "/Documents");
        FileAgent ag;
        ag.startPath   = start;
        ag.radius      = 2;
        ag.tokens      = count;
        ag.fileType    = rndBool(0.6f) ? PocFileType::TEXT : PocFileType::GENERIC;
        ag.isSensitive = true;
        ag.spreadProb  = 0.55f;
        runAgent(sys.root, ag, idCounter);
    }

    // 3. ANTIVIRUS files: count varies by node type and difficulty
    {
        int count = 0;
        if (nodeType == PocNodeType::FIREWALL) {
            count = sys.bossVariant
                ? (1 + (int)(d * 3.0f))   // boss: 1-4 (including 1 high-grade)
                : (4 + (int)(d * 8.0f));   // minions: 4-12
        } else if (nodeType != PocNodeType::PRINTER) {
            count = (int)(d * 6.0f);       // 0-6
        }
        sys.avCount = count;
        for (int i = 0; i < count; ++i) {
            FileAgent ag;
            ag.startPath  = "";   // spread from root
            ag.radius     = 3;
            ag.tokens     = 1;
            ag.fileType   = PocFileType::ANTIVIRUS;
            ag.avSub      = s_avTypes[rndInt(0, (int)s_avTypes.size()-1)];
            ag.grade      = sys.bossVariant && i == 0 ? rndInt(2,3) : rndInt(1,3);
            ag.spreadProb = 0.55f;
            runAgent(sys.root, ag, idCounter);
        }
    }

    // 4. SUPERVISOR files
    {
        int count = (nodeType == PocNodeType::PRINTER) ? 0 : (int)(d * 1.8f); // 0-1
        sys.supervisorCount = count;
        for (int i = 0; i < count; ++i) {
            FileAgent ag;
            ag.startPath  = "";
            ag.radius     = 2;
            ag.tokens     = 1;
            ag.fileType   = PocFileType::SUPERVISOR;
            ag.spreadProb = 0.4f;
            runAgent(sys.root, ag, idCounter);
        }
    }

    // 5. ARCHIVE files: rewards
    {
        int count = (nodeType == PocNodeType::FIREWALL) ? 0 : (int)(r * 4.0f); // 0-4
        sys.archiveCount = count;
        std::string start = isLinux
            ? ("home/" + user)
            : ("Users/" + user + "/Downloads");
        for (int i = 0; i < count; ++i) {
            FileAgent ag;
            ag.startPath  = start;
            ag.radius     = 1;
            ag.tokens     = 1;
            ag.fileType   = PocFileType::ARCHIVE;
            ag.spreadProb = 0.5f;
            runAgent(sys.root, ag, idCounter);
        }
    }

    // 6. PASSIVE files: environment density
    {
        int total = (nodeType == PocNodeType::FIREWALL) ? 2 : (5 + (int)(e * 25.0f)); // 5-30
        sys.passiveCount = total;

        std::string start = isLinux
            ? ("home/" + user)
            : ("Users/" + user);

        // Use several agents with different file-type preferences (agent diversity
        // ↔ paper's population of diverse GAgents placed at the same zone)
        static const PocFileType passivePool[] = {
            PocFileType::GENERIC, PocFileType::TEXT,    PocFileType::EMAIL,
            PocFileType::PICTURE, PocFileType::MUSIC,   PocFileType::VIDEO
        };

        int remaining = total;
        while (remaining > 0) {
            int tokens = std::min(remaining, rndInt(3, 8));
            PocFileType ft = sys.faxVariant
                ? PocFileType::EMAIL
                : passivePool[rndInt(0, 5)];
            FileAgent ag;
            ag.startPath  = start;
            ag.radius     = 3;
            ag.tokens     = tokens;
            ag.fileType   = ft;
            ag.spreadProb = 0.65f;
            runAgent(sys.root, ag, idCounter);
            remaining -= tokens;
        }
    }

    // 7. LOG files
    {
        std::string start = isLinux ? "var/log" : "Windows/Temp";
        FileAgent ag;
        ag.startPath  = start;
        ag.radius     = 1;
        ag.tokens     = rndInt(1, 3);
        ag.fileType   = PocFileType::LOG;
        ag.spreadProb = 0.2f;
        runAgent(sys.root, ag, idCounter);
    }

    return sys;
}

// ── Network topology ──────────────────────────────────────────────────────────

void PocGenerator::buildTopology(PocNetwork& net, const GenParams& p) {
    const int N = std::clamp(p.nodeCount, 3, 12);

    // Node type distribution weights (probabilities of each type for non-entry nodes)
    // The outer generator (GenParams) controls how many nodes exist; the inner
    // generator decides their types using these weighted distributions.
    auto pickNodeType = [&]() -> PocNodeType {
        int r = rndInt(0, 99);
        if (r < 40) return PocNodeType::COMPUTER;
        if (r < 65) return PocNodeType::SERVER;
        if (r < 80) return PocNodeType::FIREWALL;
        return PocNodeType::PRINTER;
    };

    auto pickConnType = [&]() -> PocConnType {
        int r = rndInt(0, 99);
        if (r < 60) return PocConnType::ETHERNET;
        if (r < 85) return PocConnType::WIFI;
        return PocConnType::FIBER;
    };

    // Create nodes
    for (int i = 0; i < N; ++i) {
        PocNode n;
        n.id   = i;
        n.type = (i == 0) ? PocNodeType::ENTRY_POINT : pickNodeType();

        // Generate name
        if (n.type == PocNodeType::ENTRY_POINT) {
            n.name = "ENTRY";
        } else if (n.type == PocNodeType::COMPUTER) {
            n.name = "PC-" + s_usernames[rndInt(0,(int)s_usernames.size()-1)];
        } else if (n.type == PocNodeType::SERVER) {
            n.name = "SRV-" + s_serverPurpose[rndInt(0,(int)s_serverPurpose.size()-1)];
        } else if (n.type == PocNodeType::FIREWALL) {
            n.name = "FW-" + std::to_string(rndInt(1,4));
        } else {
            n.name = "PRN-" + std::to_string(rndInt(1,3)) + "F";
        }

        net.nodes.push_back(n);
    }

    // Spanning tree: connect each new node to a random existing one.
    // Guarantees all nodes are reachable from the entry point.
    for (int i = 1; i < N; ++i) {
        PocEdge e;
        e.fromId   = rndInt(0, i-1);
        e.toId     = i;
        e.connType = pickConnType();
        net.edges.push_back(e);
    }

    // Extra edges based on connectionDensity
    int extra = (int)(N * p.connectionDensity * 1.5f);
    for (int k = 0; k < extra; ++k) {
        int a = rndInt(0, N-1);
        int b = rndInt(0, N-1);
        if (a == b) continue;
        // Check not duplicate
        bool dup = false;
        for (const auto& e : net.edges)
            if ((e.fromId==a && e.toId==b) || (e.fromId==b && e.toId==a)) { dup=true; break; }
        if (!dup) {
            PocEdge e;
            e.fromId = a; e.toId = b; e.connType = pickConnType();
            net.edges.push_back(e);
        }
    }
}

// ── BFS layout ────────────────────────────────────────────────────────────────
// Assigns positions using a layered radial layout from the entry point (node 0).

void PocGenerator::layoutNodes(PocNetwork& net) {
    const int N = (int)net.nodes.size();
    std::vector<int> layer(N, -1);
    std::vector<std::vector<int>> layerNodes;

    // Build adjacency
    std::vector<std::vector<int>> adj(N);
    for (const auto& e : net.edges) {
        adj[e.fromId].push_back(e.toId);
        adj[e.toId].push_back(e.fromId);
    }

    // BFS from node 0
    std::vector<int> queue;
    queue.push_back(0);
    layer[0] = 0;
    for (int qi = 0; qi < (int)queue.size(); ++qi) {
        int cur = queue[qi];
        for (int nb : adj[cur]) {
            if (layer[nb] == -1) {
                layer[nb] = layer[cur] + 1;
                queue.push_back(nb);
            }
        }
    }

    // Group by layer
    int maxLayer = *std::max_element(layer.begin(), layer.end());
    layerNodes.resize(maxLayer + 1);
    for (int i = 0; i < N; ++i)
        layerNodes[layer[i]].push_back(i);

    const float cx = 400.f, cy = 300.f;
    const float layerRadius = 140.f;
    const float PI = 3.14159265f;

    for (int li = 0; li <= maxLayer; ++li) {
        const auto& group = layerNodes[li];
        float radius = li * layerRadius;
        for (int k = 0; k < (int)group.size(); ++k) {
            int id = group[k];
            if (li == 0) {
                net.nodes[id].position = {cx, cy};
            } else {
                float angle = (2.f * PI * k) / (float)group.size();
                float jitterX = (float)rndInt(-15,15);
                float jitterY = (float)rndInt(-15,15);
                net.nodes[id].position = {
                    cx + radius * std::cos(angle) + jitterX,
                    cy + radius * std::sin(angle) + jitterY
                };
            }
        }
    }
}

// ── Public entry ──────────────────────────────────────────────────────────────

PocNetwork PocGenerator::generate(const GenParams& p) {
    unsigned int seed = p.seed;
    if (seed == 0)
        seed = (unsigned int)std::chrono::steady_clock::now().time_since_epoch().count();
    m_rng.seed(seed);

    PocNetwork net;
    buildTopology(net, p);
    layoutNodes(net);

    for (const auto& node : net.nodes)
        net.systems[node.id] = buildSystem(node.type, p);

    return net;
}
