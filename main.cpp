// Language: C++
// Produces: output.txt (contains routing tables, LFIBs, and simulation)

#include <bits/stdc++.h>
using namespace std;

// Task 1: Topology representation
struct Edge { int to; int cost; };
const int NUM_ROUTERS = 4;
vector<vector<Edge>> graph(NUM_ROUTERS);

void createTopology() {
    // Fixed topology:
    // R0 <-> R1 (10)
    // R0 <-> R2 (20)
    // R1 <-> R3 (20)
    // R2 <-> R3 (10)
    graph.assign(NUM_ROUTERS, {});
    graph[0].push_back({1, 10}); graph[1].push_back({0, 10});
    graph[0].push_back({2, 20}); graph[2].push_back({0, 20});
    graph[1].push_back({3, 20}); graph[3].push_back({1, 20});
    graph[2].push_back({3, 10}); graph[3].push_back({2, 10});
}

// Task 2: Dijkstra to compute RIB
struct Route { int dest; int nextHop; int cost; };

struct DijkstraResult {
    vector<int> dist;
    vector<int> parent;
};

DijkstraResult dijkstra_from(int src) {
    vector<int> dist(NUM_ROUTERS, INT_MAX);
    vector<int> parent(NUM_ROUTERS, -1);
    dist[src] = 0;
    using P = pair<int,int>;
    priority_queue<P, vector<P>, greater<P>> pq;
    pq.push({0, src});
    while (!pq.empty()) {
        auto [d,u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        for (auto &e : graph[u]) {
            if (dist[e.to] > d + e.cost) {
                dist[e.to] = d + e.cost;
                parent[e.to] = u;
                pq.push({dist[e.to], e.to});
            }
        }
    }
    return {dist, parent};
}

// Build routing table (RIB) for a source using parents produced by Dijkstra
vector<Route> build_routing_table(int src, const DijkstraResult &res) {
    vector<Route> table;
    for (int dest = 0; dest < NUM_ROUTERS; ++dest) {
        if (dest == src) continue;
        int cost = res.dist[dest];
        int nextHop = -1;
        if (cost == INT_MAX) {
            nextHop = -1; // unreachable
        } else {
            // find first hop from src towards dest by walking back from dest to src
            int cur = dest;
            int prev = res.parent[cur];
            // if parent[cur] == -1 and cur != src -> maybe direct? but here we always have connected graph
            while (prev != -1 && prev != src) {
                cur = prev;
                prev = res.parent[cur];
            }
            if (prev == -1 && src != dest) {
                bool found=false;
                for(auto &e: graph[src]) if(e.to==dest){ nextHop=dest; found=true; break;}
                if(!found) nextHop = -1;
            } else {
                nextHop = cur; // cur is the router immediately after src on the path to dest
            }
        }
        table.push_back({dest, nextHop, cost});
    }
    return table;
}

// Task 3 & Task 4: FEC and LFIB creation
struct LFIBEntry {
    string op;     // "Push", "Swap", "Pop"
    int inLabel;   // -1 if none / applies (for Push entries)
    int outLabel;  // -1 if none
    int nextHop;   // next-hop router id (-1 if deliver locally)
        // For ingress Push based on FEC, we'll store fecDest to indicate FEC (source/dest); fecDest only used for printing
    int fecDest;   // -1 if not a FEC push entry
};

vector<map<int, LFIBEntry>> lfibTables; // index by router id; map key convention:
                                        // - For "Swap" and "Pop": key = inLabel
                                        // - For "Push" (ingress FEC): use key = -fecDest (negative dest id) to indicate FEC->label

void createLFIBs() {
    lfibTables.assign(NUM_ROUTERS, {});
    // R0: push 300 for FEC dest 3. We'll store under key -3 (negative of dest) so printing can show it's a FEC entry.
    lfibTables[0][-3] = {"Push", -1, 300, 2, 3};

    // R2: swap 300 -> 777, send to R3. Key = inLabel 300
    lfibTables[2][300] = {"Swap", 300, 777, 3, -1};

    // R3: pop for inLabel 777 (deliver). Key = inLabel 777
    lfibTables[3][777] = {"Pop", 777, -1, -1, -1};

    // (Optionally) other routers may have empty LFIB entries in this sim.
}

// Task 5: Packet simulation (exact trace required by assignment)
struct Packet { int src; int dest; int label; }; // label = -1 means no label

void simulateAndPrint(ofstream &fout) {
    fout << "Simulating packet from R0 to R3...\n\n";

    Packet pkt{0, 3, -1};

    // R0 (Ingress) logic: consult FEC-to-label (we stored under key -fecDest)
    auto &r0lfib = lfibTables[0];
    auto it_fec = r0lfib.find(-pkt.dest);
    if (it_fec == r0lfib.end()) {
        // Not found; fall back (should not happen for this assignment)
        fout << "[R0] No FEC entry for R0->R" << pkt.dest << ". Forwarding using IP next hop.\n";
    } else {
        LFIBEntry e = it_fec->second;
        // Push outLabel
        pkt.label = e.outLabel;
        fout << "[R0] Packet for R3 (FEC: R0->R3). Pushing Label " << e.outLabel << ". Sending to R2.\n\n";
    }

    // R2 (Transit)
    auto &r2lfib = lfibTables[2];
    auto it_swap = r2lfib.find(pkt.label);
    if (it_swap == r2lfib.end()) {
        fout << "[R2] No LFIB entry for In-Label " << pkt.label << ". Dropping or performing IP lookup.\n\n";
    } else {
        LFIBEntry e = it_swap->second;
        int old = pkt.label;
        pkt.label = e.outLabel;
        fout << "[R2] Received packet with In-Label " << old << ". Swapping for Out-Label " << pkt.label << ". Sending to R3.\n\n";
    }

    // R3 (Egress)
    auto &r3lfib = lfibTables[3];
    auto it_pop = r3lfib.find(pkt.label);
    if (it_pop == r3lfib.end()) {
        fout << "[R3] No LFIB entry for In-Label " << pkt.label << ". Delivering via IP.\n";
    } else {
        // Pop label and deliver
        fout << "[R3] Received packet with In-Label " << pkt.label << ". Popping label. Packet delivered.\n";
        pkt.label = -1;
    }
}

// Utility: print routing tables and LFIBs to fout
void print_routing_tables(ofstream &fout) {
    fout << "===== ROUTING TABLES (RIB) =====\n\n";
    for (int src = 0; src < NUM_ROUTERS; ++src) {
        auto res = dijkstra_from(src);
        vector<Route> table = build_routing_table(src, res);

        fout << "Routing Table for Router R" << src << ":\n";
        fout << "Destination | Next Hop | Total Cost\n";
        fout << "------------------------------------\n";
        for (auto &r : table) {
            fout << "   R" << r.dest << "       |   ";
            if (r.nextHop == -1) fout << " - ";
            else fout << "R" << r.nextHop;
            fout << "      |   ";
            if (r.cost == INT_MAX) fout << "INF\n";
            else fout << r.cost << "\n";
        }
        fout << "\n";
    }
}

void print_lfib_tables(ofstream &fout) {
    fout << "===== LABEL FORWARDING TABLES (LFIB) =====\n\n";
    for (int r = 0; r < NUM_ROUTERS; ++r) {
        fout << "LFIB for Router R" << r << ":\n";
        // Print header
        fout << "Key (InLabel or -FECdest) | Operation | InLabel | OutLabel | NextHop | Notes\n";
        fout << "-----------------------------------------------------------------------\n";
        if (lfibTables[r].empty()) {
            fout << "(no LFIB entries)\n\n";
            continue;
        }
        for (auto &p : lfibTables[r]) {
            int key = p.first;
            LFIBEntry e = p.second;
            // Key printing: if key < 0 => FEC entry stored under -fecDest
            if (key < 0) {
                fout << " -FECdest=" << -key << "               | ";
            } else {
                fout << " InLabel=" << key << "             | ";
            }
            fout << e.op << "      | ";
            if (e.inLabel == -1) fout << "  -    | ";
            else fout << e.inLabel << "   | ";
            if (e.outLabel == -1) fout << "  -    | ";
            else fout << e.outLabel << "   | ";
            if (e.nextHop == -1) fout << "  -    | ";
            else fout << " R" << e.nextHop << "   | ";

            // Notes:
            if (key < 0) fout << "FEC: traffic dest R" << -key;
            else {
                if (e.op == "Swap") fout << "Swap In->Out";
                else if (e.op == "Pop") fout << "Pop and deliver";
                else fout << "";
            }
            fout << "\n";
        }
        fout << "\n";
    }
}

// -----------------------------
// main: orchestrate tasks and write to output.txt
// -----------------------------
int main() {
    createTopology();

    // Prepare output file (overwrite if exists)
    ofstream fout("output.txt", ios::trunc);
    if (!fout.is_open()) {
        cerr << "Error: cannot open output.txt for writing\n";
        return 1;
    }

    // Task 2: Print routing tables
    print_routing_tables(fout);

    // Task 3 & 4: Create and print LFIBs
    createLFIBs();
    print_lfib_tables(fout);

    // Task 5: Simulate packet forwarding (exact trace)
    fout << "===== MPLS PACKET FORWARDING SIMULATION =====\n\n";
    simulateAndPrint(fout);

    fout.close();
    return 0;
}
