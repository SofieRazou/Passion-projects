
#include <iostream>
#include <string>
#include <map>
#include <sstream>
#include <algorithm>
#include <unordered_map>
#include <vector>
#include <queue>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace std;

static map<string, string> op2kind = {
    {"lw", "M"},
    {"sw", "M"},
    {"add", "R"},
    {"addu", "R"},
    {"sub", "R"},
    {"subu", "R"},
    {"and", "R"},
    {"or", "R"},
    {"slt", "R"},
    {"sll", "S"},
    {"srl", "S"},
    {"addi", "I"},
    {"addiu", "I"},
    {"slti", "I"},
    {"nop", "N"}
};

static map<string, int> regs = {
    {"zero", 0}, {"at", 1},
    {"v0", 2}, {"v1", 3},
    {"a0", 4}, {"a1", 5},
    {"a2", 6}, {"a3", 7},
    {"t0", 8}, {"t1", 9},
    {"t2", 10}, {"t3", 11},
    {"t4", 12}, {"t5", 13},
    {"t6", 14}, {"t7", 15},
    {"s0", 16}, {"s1", 17},
    {"s2", 18}, {"s3", 19},
    {"s4", 20}, {"s5", 21},
    {"s6", 22}, {"s7", 23},
    {"t8", 24}, {"t9", 25},
    {"k0", 26}, {"k1", 27},
    {"gp", 28}, {"sp", 29},
    {"fp", 30}, {"s8", 30},
    {"ra", 31}
};

bool isNum(string word) {

    if (word.empty())
        return false;

    int start = 0;

    if (word[0] == '-' || word[0] == '+')
        start = 1;

    if (start == word.size())
        return false;

    for (int i = start; i < word.size(); i++) {

        if (word[i] < '0' || word[i] > '9')
            return false;
    }

    return true;
}

string normalizeReg(string reg) {

    if (reg.empty())
        return "";

    if (reg[0] == '$')
        reg.erase(0, 1);

    if (isNum(reg)) {

        int id = stoi(reg);

        if (id >= 0 && id < 32)
            return to_string(id);
    }

    auto it = regs.find(reg);

    if (it != regs.end())
        return to_string(it->second);

    throw runtime_error("Unknown register: " + reg);
}

// ==========================================
// Instruction class
// ==========================================

class instruction {

public:

    instruction() {
        rs = "";
        rd = "";
        rt = "";
        shamt = 0;
        idx = 0;
    }

    void setIndex(int i) {
        idx = i;
    }

    int getIndex() const {
        return idx;
    }

    void setCode(string new_code) {
        this->code = new_code;
    }

    string getCode() const {
        return code;
    }

    void setOriginal(string line) {
        original = line;
    }

    string getOriginal() const {
        return original;
    }

    void setRegs(string reg1,
                 string reg2,
                 string reg3) {

        this->rs = normalizeReg(reg1);
        this->rd = normalizeReg(reg2);
        this->rt = normalizeReg(reg3);
    }

    vector<string> getRegs() const {
        return {rs, rt, rd};
    }

    void setShift(int nshift) {
        this->shamt = nshift;
    }

    int getShift() const {
        return shamt;
    }

    // Return the source registers.

    vector<string> getReads() const {

        vector<string> result;

        if (!rs.empty() && rs != "0")
            result.push_back(rs);

        if (!rt.empty() && rt != "0" && rt != rs)
            result.push_back(rt);

        return result;
    }

    // Return the destination register.

    string getWrite() const {

        if (rd == "0")
            return "";

        return rd;
    }

    bool isLoad() const {
        return code == "lw";
    }

    // Print the original assembly instruction.

    friend ostream& operator<<(
        ostream& out,
        const instruction& instr) {

        out << instr.getOriginal();

        return out;
    }

private:

    string code;
    string original;

    string rs, rd, rt;

    int shamt;
    int idx;
};

// ==========================================
// Graph structures
// ==========================================

struct DepNode {
    instruction instr;
};

struct Edge {
    int node;
    int latency;
};

// ==========================================
// Dependency graph
// ==========================================

class DepGraph {

public:

    DepGraph(int num_instr,
             const vector<DepNode>& depNodes)

        : n(num_instr),
          adj(num_instr),
          nodes(depNodes),
          issueTime(num_instr, -1) {}

    // ======================================
    // Create RAW dependency
    // ======================================

    void makeDep(const instruction& instr1,
                 const instruction& instr2) {

        string written = instr1.getWrite();

        if (written.empty())
            return;

        for (const string& reg : instr2.getReads()) {

            if (reg == written) {

                int first = instr1.getIndex();
                int second = instr2.getIndex();

                int latency = 1;

                // Load-use hazard requires
                // two cycles of separation.

                if (instr1.isLoad())
                    latency = 2;

                adj[first].push_back({
                    second, latency
                });

                return;
            }
        }
    }

    // ======================================
    // Construct RAW dependency DAG
    // ======================================

    void createDeps() {

        adj.assign(n, {});

        unordered_map<string, int> lastWriter;

        for (int i = 0; i < n; i++) {

            const instruction& instr =
                nodes[i].instr;

            // Find the latest producer of
            // every source register.

            for (const string& reg :
                 instr.getReads()) {

                auto it = lastWriter.find(reg);

                if (it != lastWriter.end()) {

                    int writer = it->second;

                    makeDep(
                        nodes[writer].instr,
                        instr
                    );
                }
            }

            // Update the most recent writer.

            string written = instr.getWrite();

            if (!written.empty())
                lastWriter[written] = i;
        }
    }

    // ======================================
    // Check whether a direct edge exists
    // ======================================

    bool depExists(const DepNode& n1,
                   const DepNode& n2) const {

        int first = n1.instr.getIndex();
        int second = n2.instr.getIndex();

        for (const Edge& e : adj[first]) {

            if (e.node == second)
                return true;
        }

        return false;
    }

    // ======================================
    // Calculate indegree of every node
    // ======================================

    vector<int> calculateIndegree() const {

        vector<int> indegree(n, 0);

        for (int i = 0; i < n; i++) {

            for (const Edge& e : adj[i]) {

                indegree[e.node]++;
            }
        }

        return indegree;
    }

    // ======================================
    // Calculate critical path priorities
    // ======================================

    vector<int> calculatePriorities() const {

        vector<int> priority(n, 0);

        // All edges point from earlier
        // instructions to later instructions.
        //
        // Reverse traversal is sufficient.

        for (int i = n - 1; i >= 0; i--) {

            for (const Edge& e : adj[i]) {

                priority[i] = max(
                    priority[i],
                    e.latency + priority[e.node]
                );
            }
        }

        return priority;
    }

    // ======================================
    // Compiler-style list scheduling
    // ======================================

    vector<int> findPath() {

        createDeps();

        vector<int> indegree =
            calculateIndegree();

        vector<int> priority =
            calculatePriorities();

        vector<int> path;

        vector<int> earliestTime(n, 0);

        issueTime.assign(n, -1);

        int cycle = 0;

        stalls = 0;

        // Max heap:
        // {critical path priority, -index}

        priority_queue<pair<int, int>> ready;

        // Min heap:
        // {earliest issue cycle, index}

        priority_queue<
            pair<int, int>,
            vector<pair<int, int>>,
            greater<pair<int, int>>
        > waiting;

        // Initially, every instruction with
        // zero indegree is available.

        for (int i = 0; i < n; i++) {

            if (indegree[i] == 0) {

                ready.push({
                    priority[i], -i
                });
            }
        }

        while (path.size() < n) {

            // Move instructions whose latency
            // constraints have been satisfied
            // into the ready queue.

            while (!waiting.empty() &&
                   waiting.top().first <= cycle) {

                int node = waiting.top().second;

                waiting.pop();

                ready.push({
                    priority[node], -node
                });
            }

            // If no instruction is available
            // advance to the next ready cycle

            if (ready.empty()) {

                if (waiting.empty()) {

                    throw runtime_error(
                        "Invalid dependency graph"
                    );
                }

                int nextCycle = waiting.top().first;

                stalls += nextCycle - cycle;

                cycle = nextCycle;

                continue;
            }

            // Select the available instruction
            // with the highest priority.

            int current = -ready.top().second;

            ready.pop();

            path.push_back(current);

            issueTime[current] = cycle;

            // Update the successors of the
            // selected instruction.

            for (const Edge& e : adj[current]) {

                int next = e.node;

                earliestTime[next] = max(
                    earliestTime[next],
                    cycle + e.latency
                );

                indegree[next]--;

                // All dependencies scheduled.

                if (indegree[next] == 0) {

                    waiting.push({
                        earliestTime[next],
                        next
                    });
                }
            }

            // Single-issue pipeline.

            cycle++;
        }

        return path;
    }

    // ======================================
    // Calculate original number of stalls
    // ======================================

    int getOriginalStalls() const {

        vector<int> earliestTime(n, 0);

        int cycle = 0;
        int originalStalls = 0;

        for (int i = 0; i < n; i++) {

            int issue = max(
                cycle,
                earliestTime[i]
            );

            originalStalls += issue - cycle;

            for (const Edge& e : adj[i]) {

                earliestTime[e.node] = max(
                    earliestTime[e.node],
                    issue + e.latency
                );
            }

            cycle = issue + 1;
        }

        return originalStalls;
    }

    int getStalls() const {
        return stalls;
    }

    int getTotalCycles() const {

        if (n == 0)
            return 0;

        return n + 4 + stalls;
    }

    vector<DepNode> getNodes() const {
        return nodes;
    }

    // ======================================
    // Print adjacency list
    // ======================================

    void printGraph() const {

        vector<int> priority =
            calculatePriorities();

        cout << "\nDependency graph:\n";

        for (int i = 0; i < n; i++) {

            cout << "I" << i
                 << " (Priority = "
                 << priority[i] << "): ";

            for (const Edge& e : adj[i]) {

                cout << "I" << e.node
                     << "[L=" << e.latency
                     << "] ";
            }

            cout << endl;
        }
    }

    // ======================================
    // Print reordered instructions
    // ======================================

    void printPath(const vector<int>& path) const {

        cout << "\nReordered programme:\n\n";

        int cycle = 0;

        for (int node : path) {

            // Represent remaining stall
            // cycles using NOP instructions.

            while (cycle < issueTime[node]) {

                cout << "nop  # stall" << endl;

                cycle++;
            }

            cout << nodes[node].instr << endl;

            cycle++;
        }
    }

    // ======================================
    // Print performance statistics
    // ======================================

    void printStats() const {

        int originalStalls = getOriginalStalls();

        int originalCycles =
            n == 0 ? 0 : n + 4 + originalStalls;

        int optimizedCycles = getTotalCycles();

        cout << "\nPerformance statistics:\n";

        cout << "Original stalls: "
             << originalStalls << endl;

        cout << "Scheduled stalls: "
             << stalls << endl;

        cout << "Original cycles: "
             << originalCycles << endl;

        cout << "Scheduled cycles: "
             << optimizedCycles << endl;

        if (n > 0) {

            cout << "Speedup: "
                 << static_cast<double>(
                        originalCycles
                    ) / optimizedCycles
                 << "x" << endl;

            cout << "Scheduled CPI: "
                 << static_cast<double>(
                        optimizedCycles
                    ) / n
                 << endl;
        }
    }

private:

    int n;

    vector<vector<Edge>> adj;

    vector<DepNode> nodes;

    vector<int> issueTime;

    int stalls = 0;
};

// ==========================================
// Instruction parser
// ==========================================

void readInstr(vector<instruction>& prog, int n) {

    for (int i = 0; i < n; i++) {

        string s, word, code;

        if (!getline(cin, s))
            throw runtime_error("Missing instruction");

        prog[i].setOriginal(s);

        // Remove assembly comments.

        size_t comment = s.find('#');

        if (comment != string::npos)
            s.erase(comment);

        // Separate registers and memory offsets.

        for (char& c : s) {

            if (c == ',' || c == '(' || c == ')')
                c = ' ';
        }

        istringstream w(s);

        w >> code;

        if (!op2kind.count(code)) {

            throw runtime_error(
                "Unsupported instruction: " + code
            );
        }

        prog[i].setIndex(i);
        prog[i].setCode(code);

        vector<string> operands;

        int immediate = 0;

        while (w >> word) {

            if (!word.empty() && word[0] == '$') {

                operands.push_back(word.substr(1));
            }

            else if (isNum(word)) {

                immediate = stoi(word);
            }
        }

        string rs = "";
        string rd = "";
        string rt = "";

        string kind = op2kind.at(code);

        // lw rt, offset(rs)
        // Writes rt, reads rs.

        if (code == "lw" &&
            operands.size() == 2) {

            rd = operands[0];
            rs = operands[1];
        }

        // sw rt, offset(rs)
        // Reads both registers.

        else if (code == "sw" &&
                 operands.size() == 2) {

            rt = operands[0];
            rs = operands[1];
        }

        // add rd, rs, rt

        else if (kind == "R" &&
                 operands.size() == 3) {

            rd = operands[0];
            rs = operands[1];
            rt = operands[2];
        }

        // addi rt, rs, immediate
        // sll rd, rt, shamt

        else if ((kind == "I" || kind == "S") &&
                 operands.size() == 2) {

            rd = operands[0];
            rs = operands[1];
        }

        else if (kind == "N" && operands.empty()) {

            // nop has no dependencies.
        }

        else {

            throw runtime_error(
                "Invalid operands: " + s
            );
        }

        prog[i].setRegs(rs, rd, rt);

        prog[i].setShift(immediate);
    }
}

// ==========================================
// Main
// ==========================================

int main() {

    int n;

    cout << "Please enter number of programme "
         << "instructions:\n";

    if (!(cin >> n) || n < 0)
        return 1;

    cin.ignore(
        numeric_limits<streamsize>::max(),
        '\n'
    );

    vector<instruction> prog(n);

    try {

        readInstr(prog, n);

        vector<DepNode> depNodes;

        for (const instruction& instr : prog) {

            depNodes.push_back({instr});
        }

        DepGraph graph(n, depNodes);

        vector<int> path = graph.findPath();

        graph.printGraph();

        graph.printPath(path);

        graph.printStats();
    }

    catch (const exception& e) {

        cerr << e.what() << endl;

        return 1;
    }

    return 0;
}
