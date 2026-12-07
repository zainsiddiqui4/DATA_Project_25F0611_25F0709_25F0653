/*
=====================================================================
  MayDay-404 - Console Air Traffic Control Game
  CL2001 Data Structures - Semester Project (BCS 3, Fall 2026)

  FILE 2 of 3 - Zain ul Abideen (25F-0611)
  Module 6   SpaceGraph        adjacency list + adjacency matrix
  Module 8   RouteFinder       Dijkstra with a min-heap (DistanceHeap)
  Module 9   RadarMST          Prim's algorithm with a min-heap
  Module 11  LeaderBoard       reading the .txt files and the leaderboard
  Module 10  Landing routes (Dijkstra clearance)
             Cyber attacks (alert, corridor loss, tower degraded, counter)
  Menu options: 07, 08, 11, 16, 20, 21
=====================================================================
*/
#include "MayDay404.h"

// =====================================================================
//  MODULE 6: Airspace Network (adjacency list + adjacency matrix)
// =====================================================================

// adds a corridor node at the end of a list (keeps the file order)
void SpaceGraph::append(int from, int to, int weight) {
    AdjNode* node = new AdjNode;
    node->to = to;
    node->weight = weight;
    node->next = nullptr;
    if (adjList[from] == nullptr) { adjList[from] = node; return; }
    AdjNode* last = adjList[from];
    while (last->next != nullptr) last = last->next;
    last->next = node;
}

// deletes the node going to "to" from the list of "from"
void SpaceGraph::unlink(int from, int to) {
    AdjNode* prev = nullptr;
    AdjNode* cur = adjList[from];
    while (cur != nullptr && cur->to != to) { prev = cur; cur = cur->next; }
    if (cur == nullptr) return;
    if (prev == nullptr) adjList[from] = cur->next;
    else prev->next = cur->next;
    delete cur;
}

bool SpaceGraph::valid(int i) { return i >= 0 && i < count; }

SpaceGraph::SpaceGraph() {
    count = 0;
    names = new string[MAX_SECTORS];
    adjList = new AdjNode*[MAX_SECTORS];
    matrix = new int*[MAX_SECTORS];
    for (int i = 0; i < MAX_SECTORS; i++) {
        adjList[i] = nullptr;
        matrix[i] = new int[MAX_SECTORS];
    }
    clear();
}

SpaceGraph::~SpaceGraph() {
    clear();
    for (int i = 0; i < MAX_SECTORS; i++) delete[] matrix[i];
    delete[] matrix;
    delete[] adjList;
    delete[] names;
}

// removes every sector and corridor
void SpaceGraph::clear() {
    for (int i = 0; i < MAX_SECTORS; i++) {
        while (adjList[i] != nullptr) { AdjNode* n = adjList[i]->next; delete adjList[i]; adjList[i] = n; }
        for (int j = 0; j < MAX_SECTORS; j++) matrix[i][j] = 0;
    }
    count = 0;
}

// finds a sector from the full name, the start of the name ("Alpha") or a runway number ("17")
int SpaceGraph::findSector(string name) {
    name = toLower(trim(name));
    if (name.length() < 2) return -1;
    if (name.length() == 2 && name[0] >= '0' && name[0] <= '9' && name[1] >= '0' && name[1] <= '9') name = "runway " + name;
    for (int i = 0; i < count; i++) if (toLower(names[i]) == name) return i;
    for (int i = 0; i < count; i++) if (startsWith(toLower(names[i]), name)) return i;
    return -1;
}

// adds a sector and returns its index (the old index if the name already exists)
int SpaceGraph::addSector(string name) {
    name = trim(name);
    for (int i = 0; i < count; i++) if (toLower(names[i]) == toLower(name)) return i;
    if (count == MAX_SECTORS || name == "") return -1;
    names[count] = name;
    return count++;
}

// two-way corridor: both the list and the matrix are updated
bool SpaceGraph::addCorridor(int from, int to, int weight) {
    if (!valid(from) || !valid(to) || from == to || weight <= 0) return false;
    removeCorridor(from, to);                 // a repeated corridor only gets its new weight
    append(from, to, weight);
    append(to, from, weight);
    matrix[from][to] = matrix[to][from] = weight;
    return true;
}

bool SpaceGraph::removeCorridor(int from, int to) {
    if (!valid(from) || !valid(to) || matrix[from][to] == 0) return false;
    unlink(from, to);
    unlink(to, from);
    matrix[from][to] = matrix[to][from] = 0;
    return true;
}

int SpaceGraph::getWeight(int from, int to) { return (valid(from) && valid(to)) ? matrix[from][to] : 0; }   // O(1) lookup
string SpaceGraph::getName(int i) { return valid(i) ? names[i] : "Unknown"; }
int SpaceGraph::getSectorCount() { return count; }
AdjNode* SpaceGraph::getNeighbors(int i) { return valid(i) ? adjList[i] : nullptr; }
bool SpaceGraph::isRunway(int i) { return valid(i) && startsWith(toLower(names[i]), "runway"); }

// only Runway 12 and Runway 09 can take emergency landings
bool SpaceGraph::isEmergencyRunway(int i) {
    return valid(i) && (startsWith(toLower(names[i]), "runway 12") || startsWith(toLower(names[i]), "runway 09"));
}

void SpaceGraph::displayAdjacencyList() {
    cout << "ADJACENCY LIST (weights in ticks, 1 tick = 30 s)" << endl;
    for (int i = 0; i < count; i++) {
        cout << "  [" << pad(to_string(i) + "]", 4) << pad(names[i], 23) << ": ";
        for (AdjNode* n = adjList[i]; n != nullptr; n = n->next)
            cout << names[n->to] << " (" << n->weight << ")" << (n->next != nullptr ? ", " : "");
        cout << endl;
    }
}

void SpaceGraph::displayAdjacencyMatrix() {
    cout << "ADJACENCY MATRIX (numbers match the list above, . = no corridor)" << endl << "      ";
    for (int j = 0; j < count; j++) cout << pad(to_string(j), 4);
    cout << endl;
    for (int i = 0; i < count; i++) {
        cout << "  " << pad(to_string(i), 4);
        for (int j = 0; j < count; j++) cout << pad(matrix[i][j] == 0 ? "." : to_string(matrix[i][j]), 4);
        cout << endl;
    }
}

// =====================================================================
//  DistanceHeap: array min-heap of (distance, sector) pairs for Dijkstra and Prim
// =====================================================================
void DistanceHeap::swapItems(int i, int j) {
    int d = dist[i]; dist[i] = dist[j]; dist[j] = d;
    int s = sector[i]; sector[i] = sector[j]; sector[j] = s;
}

DistanceHeap::DistanceHeap() { size = 0; }
bool DistanceHeap::isEmpty() { return size == 0; }

void DistanceHeap::insert(int s, int d) {
    if (size == MAX_SECTORS * MAX_SECTORS) return;
    dist[size] = d;
    sector[size] = s;
    int i = size++;
    while (i > 0 && dist[i] < dist[(i - 1) / 2]) { swapItems(i, (i - 1) / 2); i = (i - 1) / 2; }
}

// takes out the pair with the smallest distance
void DistanceHeap::extractMin(int& s, int& d) {
    s = sector[0];
    d = dist[0];
    size--;
    dist[0] = dist[size];
    sector[0] = sector[size];
    int i = 0;
    while (true) {
        int l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < size && dist[l] < dist[best]) best = l;
        if (r < size && dist[r] < dist[best]) best = r;
        if (best == i) return;
        swapItems(i, best);
        i = best;
    }
}

// =====================================================================
//  MODULE 8: Fastest Intercept Route (Dijkstra)
// =====================================================================
RouteFinder::RouteFinder(SpaceGraph* g) { graph = g; }

Route RouteFinder::findFastestRoute(int source, int destination) {
    Route result;
    result.count = 0;
    result.totalCost = 0;
    int n = graph->getSectorCount();
    if (source < 0 || destination < 0 || source >= n || destination >= n || source == destination) return result;
    int dist[MAX_SECTORS], parent[MAX_SECTORS];
    bool done[MAX_SECTORS];
    for (int i = 0; i < n; i++) { dist[i] = INF; parent[i] = -1; done[i] = false; }
    dist[source] = 0;
    DistanceHeap heap;
    heap.insert(source, 0);
    while (!heap.isEmpty()) {
        int cur, d;
        heap.extractMin(cur, d);                      // closest sector that is not finished
        if (done[cur]) continue;
        done[cur] = true;
        if (cur == destination) break;
        if (graph->isRunway(cur) && cur != source) continue;   // planes do not fly through a runway
        for (AdjNode* a = graph->getNeighbors(cur); a != nullptr; a = a->next) {
            int w = graph->getWeight(cur, a->to);     // weight from the matrix
            if (!done[a->to] && dist[cur] + w < dist[a->to]) {
                dist[a->to] = dist[cur] + w;
                parent[a->to] = cur;
                heap.insert(a->to, dist[a->to]);
            }
        }
    }
    if (dist[destination] == INF) return result;
    int reversed[MAX_SECTORS], len = 0;              // parent-pointer tracing, then reverse
    for (int s = destination; s != -1; s = parent[s]) reversed[len++] = s;
    for (int i = 0; i < len; i++) result.sectors[i] = reversed[len - 1 - i];
    result.count = len;
    result.totalCost = dist[destination];
    return result;
}

void RouteFinder::printRoute(Route r) {
    if (r.count == 0) { cout << "  No route found (corridors missing or disabled)." << endl; return; }
    cout << "  Route: ";
    for (int i = 0; i < r.count; i++) cout << graph->getName(r.sectors[i]) << (i < r.count - 1 ? " -> " : "\n");
    cout << "  Hops: " << r.count - 1 << "   Total: " << r.totalCost << " tick(s) = " << r.totalCost * 30 << " seconds" << endl;
}

// closest reachable runway (only emergency runways if asked), -1 if none
int RouteFinder::findNearestRunway(int source, bool emergencyOnly) {
    int best = -1, bestCost = INF;
    for (int i = 0; i < graph->getSectorCount(); i++) {
        if (!graph->isRunway(i) || (emergencyOnly && !graph->isEmergencyRunway(i))) continue;
        Route r = findFastestRoute(source, i);
        if (r.count >= 2 && r.totalCost < bestCost) { best = i; bestCost = r.totalCost; }
    }
    return best;
}

// =====================================================================
//  MODULE 9: Minimum Radar Coverage (Prim's MST)
// =====================================================================

// DFS over the MST corridors only, without one corridor; returns sectors reached
int RadarMST::reachableWithout(int skipped) {
    bool visited[MAX_SECTORS] = { false };
    IntStack st;
    st.push(start);
    int reached = 0;
    while (!st.isEmpty()) {
        int cur = st.pop();
        if (visited[cur]) continue;
        visited[cur] = true;
        reached++;
        for (int e = 0; e < edges; e++) {
            if (e == skipped) continue;
            if (from[e] == cur && !visited[to[e]]) st.push(to[e]);
            if (to[e] == cur && !visited[from[e]]) st.push(from[e]);
        }
    }
    return reached;
}

RadarMST::RadarMST(SpaceGraph* g) { graph = g; edges = total = start = 0; }

// Prim's algorithm from the Control Tower: always add the cheapest corridor to a new sector
void RadarMST::computeMST() {
    edges = total = 0;
    int n = graph->getSectorCount();
    start = graph->findSector("Control Tower");
    if (start < 0) start = 0;
    bool inTree[MAX_SECTORS];
    int best[MAX_SECTORS], parent[MAX_SECTORS];
    for (int i = 0; i < n; i++) { inTree[i] = false; best[i] = INF; parent[i] = -1; }
    DistanceHeap heap;
    heap.insert(start, 0);
    while (!heap.isEmpty()) {
        int cur, w;
        heap.extractMin(cur, w);
        if (inTree[cur]) continue;
        inTree[cur] = true;
        if (parent[cur] != -1) {
            from[edges] = parent[cur];
            to[edges] = cur;
            weight[edges] = graph->getWeight(parent[cur], cur);
            total += weight[edges++];
        }
        for (AdjNode* a = graph->getNeighbors(cur); a != nullptr; a = a->next) {
            if (!inTree[a->to] && a->weight < best[a->to]) {
                best[a->to] = a->weight;
                parent[a->to] = cur;
                heap.insert(a->to, a->weight);
            }
        }
    }
}

void RadarMST::displayMST() {
    cout << "MINIMUM RADAR COVERAGE (Prim's MST from " << graph->getName(start) << ")" << endl;
    for (int e = 0; e < edges; e++)
        cout << "  " << pad(graph->getName(from[e]), 23) << " -- " << pad(graph->getName(to[e]), 23) << ": " << weight[e] << " tick(s)" << endl;
    cout << "  Corridors: " << edges << "   Total cost: " << total << " tick(s)   Sectors covered: "
         << edges + 1 << " of " << graph->getSectorCount() << endl;
}

// removes each MST corridor one at a time: every removal must disconnect the network
void RadarMST::verifyConnectivity() {
    bool allNeeded = true;
    cout << "VERIFY: removing one MST corridor at a time" << endl;
    for (int e = 0; e < edges; e++) {
        int reached = reachableWithout(e);
        if (reached == edges + 1) allNeeded = false;
        cout << "  without " << pad(graph->getName(from[e]) + " -- " + graph->getName(to[e]), 48)
             << (reached < edges + 1 ? "DISCONNECTED" : "still connected") << " (" << reached << "/" << edges + 1 << ")" << endl;
    }
    if (edges > 0 && allNeeded) cout << "  Every corridor is needed (n - 1 corridors), so the network is minimal." << endl;
}

// =====================================================================
//  MODULE 11: File Persistence (.txt files and leaderboard)
// =====================================================================

// default rules (used when rules.txt is missing or has bad values)
GameRules::GameRules() {
    maxTicks = 30; startCred = 100; wrongPenalty = 5; hijackFail = 20; cyberFail = 15; runwayPenalty = 10;
    crashPenalty = 50; casualtyPenalty = 10; hijackGain = 20; cyberGain = 15; warGain = 30; missingGain = 20; landingGain = 2;
    winCondition = "Survive All Ticks";
    loseCondition = "Crash_OR_Hijack_OR_CyberBreach_OR_WarFailure_OR_CredibilityZero";
}

// gives the next non-empty line of a data file and skips its header line
bool LeaderBoard::nextLine(ifstream& file, string& line, bool& headerDone, string headerWord) {
    while (getline(file, line)) {
        line = trim(line);
        if (line == "") continue;
        if (!headerDone) {
            headerDone = true;
            if (startsWith(toLower(line), headerWord)) continue;
        }
        return true;
    }
    return false;
}

void LeaderBoard::badLine(string file, string line) { cout << "[Warning] bad line in " << file << " skipped: " << line << endl; }

// WIN above LOSE, then higher credibility, then more ticks, then the newer date
bool LeaderBoard::ranksHigher(LeaderEntry* a, LeaderEntry* b) {
    if (a->result != b->result) return a->result == "WIN";
    if (a->cred != b->cred) return a->cred > b->cred;
    if (a->ticks != b->ticks) return a->ticks > b->ticks;
    return dateValue(a->date) > dateValue(b->date);
}

// "Key = Value" lines; a missing file or bad values keep the defaults
void LeaderBoard::loadRules(string filename, GameRules& r) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Warning] " << filename << " not found - default rules are used." << endl; return; }
    const string keys[13] = { "max ticks", "starting credibility", "wrong command penalty", "failed hijack penalty",
        "failed cyber penalty", "non emergency runway penalty", "crash penalty", "medical casualty penalty",
        "hijack counter gain", "cyber counter gain", "war counter gain", "missing found gain", "safe landing gain" };
    int* values[13] = { &r.maxTicks, &r.startCred, &r.wrongPenalty, &r.hijackFail, &r.cyberFail, &r.runwayPenalty,
        &r.crashPenalty, &r.casualtyPenalty, &r.hijackGain, &r.cyberGain, &r.warGain, &r.missingGain, &r.landingGain };
    string line, p[2];
    int bad = 0, number;
    while (getline(file, line)) {
        if (trim(line) == "") continue;
        bool used = false;
        if (splitLine(line, '=', p, 2) == 2) {
            string key = toLower(p[0]);
            if (key == "win condition") { r.winCondition = p[1]; used = true; }
            if (key == "lose condition") { r.loseCondition = p[1]; used = true; }
            for (int i = 0; i < 13; i++)
                if (key == keys[i] && toInt(p[1], number) && number >= 0) { *values[i] = number; used = true; }
        }
        if (!used) bad++;
    }
    GameRules defaults;
    if (r.maxTicks < 1 || r.maxTicks > 100) { r.maxTicks = defaults.maxTicks; bad++; }
    if (r.startCred < 1 || r.startCred > MAX_CRED) { r.startCred = defaults.startCred; bad++; }
    if (bad > 0) cout << "[Warning] " << bad << " bad value(s) in " << filename << " - defaults kept for them." << endl;
}

// reads a plain text file into lines[] and returns the number of lines
int LeaderBoard::loadTextLines(string filename, string lines[], int maxLines) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Warning] " << filename << " not found." << endl; return 0; }
    int n = 0;
    while (n < maxLines && getline(file, lines[n])) {
        if (lines[n] != "" && lines[n][lines[n].length() - 1] == '\r') lines[n].erase(lines[n].length() - 1);
        n++;
    }
    return n;
}

// airspace.txt: From|To|WeightTicks
bool LeaderBoard::loadAirspace(string filename, SpaceGraph& graph) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Error] " << filename << " not found - the airspace can not be built." << endl; return false; }
    string line, p[3];
    bool header = false;
    int corridors = 0, w;
    while (nextLine(file, line, header, "from")) {
        bool ok = splitLine(line, '|', p, 3) == 3 && toInt(p[2], w);
        if (ok) {
            int from = graph.addSector(p[0]);
            int to = graph.addSector(p[1]);
            ok = graph.addCorridor(from, to, w);
        }
        if (ok) corridors++;
        else badLine(filename, line);
    }
    if (corridors == 0) cout << "[Error] " << filename << " has no valid corridors." << endl;
    return corridors > 0;
}

// flights.txt: arrival tick 0 -> registry, later flights wait in the scheduled list
bool LeaderBoard::loadFlights(string filename, Registration& registry, Flight*& scheduledHead, SpaceGraph& graph) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Error] " << filename << " not found." << endl; return false; }
    string line, p[11];
    bool header = false;
    while (nextLine(file, line, header, "callsign")) {
        Flight* f = new Flight;
        int sector = -1, runway = -1;
        bool ok = splitLine(line, '|', p, 11) == 11;
        if (ok) {
            f->callsign = toUpper(p[0]);
            sector = graph.findSector(p[7]);
            runway = graph.findSector(p[8]);
            ok = isCode(f->callsign) && p[1] != "" && p[2] != "" && toInt(p[5], f->passengerCount) && f->passengerCount >= 0
                && toInt(p[6], f->fuelRemaining) && f->fuelRemaining > 0 && sector >= 0 && !graph.isRunway(sector) && runway >= 0
                && toInt(p[9], f->priorityLevel) && isArrivalPriority(f->priorityLevel) && toInt(p[10], f->arrivalTick) && f->arrivalTick >= 0;
        }
        if (ok && registry.findFlight(f->callsign) != nullptr) ok = false;     // repeated callsign
        for (Flight* s = scheduledHead; ok && s != nullptr; s = s->next)
            if (s->callsign == f->callsign) ok = false;
        if (!ok) { badLine(filename, line); delete f; continue; }
        f->aircraftType = p[1]; f->airline = p[2]; f->origin = p[3]; f->destination = p[4];
        f->currentSector = graph.getName(sector);
        f->assignedRunway = graph.getName(runway);
        if (f->arrivalTick == 0) registry.addFlight(f);
        else if (scheduledHead == nullptr) scheduledHead = f;      // add at the end of the scheduled list
        else {
            Flight* last = scheduledHead;
            while (last->next != nullptr) last = last->next;
            last->next = f;
        }
    }
    return true;
}

// crew.txt: EmployeeID|Name|Role|AssignedCallsign
void LeaderBoard::loadCrew(string filename, Registration& registry) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Warning] " << filename << " not found - no crew loaded." << endl; return; }
    string line, p[4];
    bool header = false;
    while (nextLine(file, line, header, "employeeid")) {
        CrewMember* c = new CrewMember;
        bool ok = splitLine(line, '|', p, 4) == 4 && isCode(p[0]) && p[1] != "" && p[2] != "" && p[3] != "";
        if (ok) {
            c->employeeID = toUpper(p[0]); c->name = p[1]; c->role = p[2]; c->assignedCallsign = toUpper(p[3]);
            ok = registry.addCrew(c);                              // fails for a repeated ID
        }
        if (!ok) { badLine(filename, line); delete c; }
    }
}

// scenario.txt: Tick|EventType|Target. Returns the number of events.
int LeaderBoard::loadScenario(string filename, ScenarioEvent events[], int maxEvents) {
    ifstream file(filename.c_str());
    if (!file.is_open()) { cout << "[Warning] " << filename << " not found - no events this game." << endl; return 0; }
    string line, p[3];
    bool header = false;
    int n = 0;
    while (n < maxEvents && nextLine(file, line, header, "tick")) {
        if (splitLine(line, '|', p, 3) == 3 && toInt(p[0], events[n].tick) && events[n].tick >= 0 && p[1] != "" && p[2] != "") {
            events[n].type = toLower(p[1]);
            events[n].target = p[2];
            n++;
        }
        else badLine(filename, line);
    }
    return n;
}

// appends one result: #|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date
void LeaderBoard::saveResult(string cro, string result, int cred, int ticks, int crash, int hijack, int breach) {
    int entries = 0;
    bool exists = false, endsWithNewLine = true;
    ifstream in("leaderboard.txt");
    if (in.is_open()) {
        exists = true;
        string line, p[9];
        while (getline(in, line)) {
            endsWithNewLine = !in.eof();          // the last line had no line break
            if (splitLine(trim(line), '|', p, 9) == 9 && trim(line)[0] != '#') entries++;
        }
        in.close();
    }
    ofstream out("leaderboard.txt", ios::app);
    if (!out.is_open()) { cout << "[Error] could not write leaderboard.txt" << endl; return; }
    if (!endsWithNewLine) out << endl;
    if (!exists) out << "#|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date" << endl;
    out << entries + 1 << "|" << cro << "|" << result << "|" << cred << "|" << ticks << "|"
        << crash << "|" << hijack << "|" << breach << "|" << today() << endl;
}

// reads all results into a sorted linked list (insertion sort) and prints them
void LeaderBoard::displayLeaderboard() {
    ifstream file("leaderboard.txt");
    if (!file.is_open()) { cout << "No leaderboard yet. Finish a game to create leaderboard.txt." << endl; return; }
    LeaderEntry* head = nullptr;
    string line, p[9];
    bool header = false;
    while (nextLine(file, line, header, "#")) {
        LeaderEntry* e = new LeaderEntry;
        if (splitLine(line, '|', p, 9) != 9 || !toInt(p[3], e->cred) || !toInt(p[4], e->ticks) || !toInt(p[5], e->crash)
            || !toInt(p[6], e->hijack) || !toInt(p[7], e->breach)) {
            badLine("leaderboard.txt", line);
            delete e;
            continue;
        }
        e->cro = p[1]; e->result = toUpper(p[2]); e->date = p[8];
        if (head == nullptr || ranksHigher(e, head)) { e->next = head; head = e; }   // insert at its sorted place
        else {
            LeaderEntry* cur = head;
            while (cur->next != nullptr && !ranksHigher(e, cur->next)) cur = cur->next;
            e->next = cur->next;
            cur->next = e;
        }
    }
    cout << endl;
    border();
    boxLine("                 MAYDAY-404 LEADERBOARD");
    border();
    cout << "  #   CRO             Result  Cred  Ticks  Crash  Hijack  Breach  Date" << endl;
    for (int rank = 1; head != nullptr; rank++) {
        LeaderEntry* e = head;
        cout << "  " << pad(to_string(rank), 4) << pad(e->cro, 16) << pad(e->result, 8) << pad(to_string(e->cred), 6)
             << pad(to_string(e->ticks), 7) << pad(to_string(e->crash), 7) << pad(to_string(e->hijack), 8)
             << pad(to_string(e->breach), 8) << e->date << endl;
        head = head->next;
        delete e;
    }
}

// =====================================================================
//  MODULE 10 (Zain's part): landing routes and cyber attacks
// =====================================================================

// landing clearance: Dijkstra gives the route and the flight starts to move on it
bool GameEngine::startApproach(Flight* f, int runway) {
    Route r = router.findFastestRoute(graph.findSector(f->currentSector), runway);
    if (r.count < 2) return false;
    for (int i = 0; i < r.count; i++) f->route[i] = r.sectors[i];
    f->routeLength = r.count;
    f->routeStep = 0;
    f->ticksToNext = graph.getWeight(r.sectors[0], r.sectors[1]);
    f->assignedRunway = graph.getName(runway);
    f->status = "Cleared";
    landing.removeFlight(f);
    return true;
}

void GameEngine::printVector(Flight* f) {
    int total = f->ticksToNext;
    cout << "  Vector: " << graph.getName(f->route[f->routeStep]);
    for (int i = f->routeStep + 1; i < f->routeLength; i++) {
        cout << " -> " << graph.getName(f->route[i]);
        if (i > f->routeStep + 1) total += graph.getWeight(f->route[i - 1], f->route[i]);
    }
    cout << "  (" << total << " tick(s))" << endl;
}

// cyber: after the window one corridor is disabled, +1 tick tower degraded, +2 ticks breach
void GameEngine::checkCyberAlerts() {
    for (CyberAlert* a = alertHead; a != nullptr && !gameOver; a = a->next) {
        int waited = tick - a->startTick;
        if (a->stage == 0 && waited >= a->window) {
            a->stage = 1;
            int s = graph.findSector(a->sector);
            int list[MAX_SECTORS], n = 0;
            for (AdjNode* x = graph.getNeighbors(s); x != nullptr; x = x->next) list[n++] = x->to;
            if (n > 0) {                  // a random corridor of the attacked sector goes down
                int other = list[rand() % n];
                graph.removeCorridor(s, other);
                a->disabledCorridor = a->sector + " <-> " + graph.getName(other);
                history.logCommand(tick, "CORRIDOR DISABLED", a->disabledCorridor);
            }
            cout << endl;
            border();
            boxLine("*** CYBER ATTACK ESCALATED (" + CYBER_GROUP[a->group] + ") ***");
            boxLine("DISABLED: " + (n > 0 ? a->disabledCorridor : "no corridor left"));
            border();
            cout << "Cyber alert on " << a->sector << " was not countered. ";
            penalty(rules.cyberFail);
        }
        else if (a->stage == 1 && waited >= a->window + 1) {
            a->stage = 2;
            towerDegraded = true;
            cout << endl;
            border();
            boxLine("*** CONTROL TOWER DEGRADED ***");
            boxLine("Routing commands (06, 07, 08, 20) now cost 2 actions.");
            boxLine("Counter the attack on " + a->sector + " now or lose!");
            border();
        }
        else if (a->stage == 2 && waited >= a->window + 2) {
            breaches++;
            endGame(false, "Cyber breach - " + CYBER_GROUP[a->group] + " took over the Control Tower");
        }
    }
}

void GameEngine::startCyber(string sectorName) {
    int s = graph.findSector(sectorName);
    if (s < 0 || graph.isRunway(s)) s = randomSector();
    if (s < 0) return;
    for (CyberAlert* a = alertHead; a != nullptr; a = a->next) if (a->sector == graph.getName(s)) return;
    CyberAlert* a = new CyberAlert;
    a->sector = graph.getName(s);
    a->group = rand() % 3;
    a->window = CYBER_WINDOW[a->group];
    a->startTick = tick;
    a->stage = 0;
    a->next = alertHead;
    alertHead = a;
    cout << endl;
    border();
    boxLine("*** CYBER ALERT ***");
    boxLine("Radar relay of " + a->sector + " reports intrusion");
    boxLine("by " + CYBER_GROUP[a->group] + " (" + CYBER_MOTIVE[a->group] + ").");
    boxLine("PRIORITY:  CYBER (Level 3)   WINDOW: " + to_string(a->window) + " tick(s)");
    border();
    history.logCommand(tick, "EVENT CYBER", a->sector);
}

// ---------------- menu options ----------------

// [07] clear one flight for a runway chosen by the CRO
bool GameEngine::clearFlight() {
    Flight* f = askFlight();
    if (f == nullptr) return false;
    if (f->status == "Cleared") { wrongCommand(f->callsign + " is already cleared - use Reroute (08)"); return false; }
    if (f->priorityLevel == 2) { wrongCommand(f->callsign + " is hijacked - intercept it first (09)"); return false; }
    int runway = askRunway("Runway: ");
    if (runway < 0) return false;
    Snapshot* s = snapshotOf(f, "CLEAR", history.newCommandNumber());
    if (!startApproach(f, runway)) {
        delete s;
        wrongCommand(f->callsign + " can not reach " + graph.getName(runway) + " from " + f->currentSector);
        return false;
    }
    cout << "CRO: \"" << f->callsign << ", cleared for landing " << f->assignedRunway << ".\"" << endl;
    cout << pilotOf(f) << ": \"Wilco, cleared " << f->assignedRunway << ", " << f->callsign << ".\"" << endl;
    printVector(f);
    if (f->priorityLevel == 1) {          // clearing a war aircraft forces it to land
        cout << "Bandit " << f->callsign << " forced down. ";
        s->credGained = warHandled(f);
        s->resolvedGained = 1;
    }
    else if (f->priorityLevel <= 8 && !graph.isEmergencyRunway(runway))
        cout << "Warning: emergency flight on a non-emergency runway - penalty on landing." << endl;
    history.pushSnapshot(s);
    history.logCommand(tick, "Clear for " + f->assignedRunway, f->callsign);
    return true;
}

// [08] give a flight another runway (this also handles a weather diversion)
bool GameEngine::rerouteFlight() {
    Flight* f = askFlight();
    if (f == nullptr) return false;
    if (f->priorityLevel <= 2) { wrongCommand(f->callsign + " is a threat - use Clear (07) or Intercept (09)"); return false; }
    int runway = askRunway("Alternate runway: ");
    if (runway < 0) return false;
    if (graph.getName(runway) == f->assignedRunway) { wrongCommand(f->callsign + " is already assigned to " + f->assignedRunway); return false; }
    if (router.findFastestRoute(graph.findSector(f->currentSector), runway).count < 2) {
        wrongCommand(f->callsign + " can not reach " + graph.getName(runway));
        return false;
    }
    Snapshot* s = snapshotOf(f, "REROUTE", history.newCommandNumber());
    if (f->status == "Cleared") startApproach(f, runway);
    else f->assignedRunway = graph.getName(runway);
    cout << "CRO: \"" << f->callsign << ", vector to " << f->assignedRunway << ".\"" << endl;
    cout << pilotOf(f) << ": \"Roger, " << f->assignedRunway << ", wilco.\"" << endl;
    if (f->status == "Cleared") printVector(f);
    if (f->priorityLevel == 7) {
        cout << "Weather diversion handled - " << f->callsign << " is back to normal flow." << endl;
        setPriority(f, 9);
        resolved++;
        s->resolvedGained = 1;
    }
    history.pushSnapshot(s);
    history.logCommand(tick, "Reroute to " + f->assignedRunway, f->callsign);
    return true;
}

// [11] counter the cyber attack on a sector
bool GameEngine::counterCyber() {
    if (alertHead == nullptr) { wrongCommand("there is no active cyber alert"); return false; }
    string text = readLine("Sector: ");
    int s = graph.findSector(text);
    CyberAlert* prev = nullptr;
    CyberAlert* a = alertHead;
    while (a != nullptr && (s < 0 || a->sector != graph.getName(s))) { prev = a; a = a->next; }
    if (a == nullptr) { wrongCommand("there is no cyber alert on '" + text + "'"); return false; }
    Snapshot* snap = new Snapshot;           // the alert is saved for undo
    snap->commandNumber = history.newCommandNumber();
    snap->action = "COUNTER";
    snap->callsign = a->sector;
    snap->alertGroup = a->group;
    snap->alertWindow = a->window;
    snap->alertStart = a->startTick;
    snap->alertStage = a->stage;
    snap->alertCorridor = a->disabledCorridor;
    if (prev == nullptr) alertHead = a->next; // unlink and delete the alert
    else prev->next = a->next;
    delete a;
    towerDegraded = false;
    for (CyberAlert* x = alertHead; x != nullptr; x = x->next) if (x->stage == 2) towerDegraded = true;
    cout << "CRO: \"Counter-cyber protocol engaged on " << snap->callsign << ".\"" << endl;
    cout << CYBER_GROUP[snap->alertGroup] << " locked out. Alert resolved. ";
    resolved++;
    snap->resolvedGained = 1;
    snap->credGained = gain(rules.cyberGain);
    history.pushSnapshot(snap);
    history.logCommand(tick, "Counter cyber attack", snap->callsign);
    return true;
}

// [16] adjacency list and adjacency matrix of the airspace (free option)
void GameEngine::showAirspace() {
    graph.displayAdjacencyList();
    graph.displayAdjacencyMatrix();
}

// [20] Dijkstra from any sector to a runway
bool GameEngine::fastestRoute() {
    int source = askSector("Source sector: ", "");
    if (source < 0) return false;
    string text = readLine("Destination runway (or E = nearest emergency runway): ");
    int dest = (toUpper(text) == "E") ? router.findNearestRunway(source, true) : graph.findSector(text);
    if (toUpper(text) != "E" && !graph.isRunway(dest)) { wrongCommand("runway '" + text + "' does not exist"); return false; }
    cout << "DIJKSTRA FASTEST ROUTE: " << graph.getName(source) << " -> " << graph.getName(dest) << endl;
    router.printRoute(router.findFastestRoute(source, dest));
    history.logCommand(tick, "Fastest route to " + graph.getName(dest), graph.getName(source));
    return true;
}

// [21] Prim's MST from the Control Tower and the connectivity check
bool GameEngine::radarCoverage() {
    mst.computeMST();
    mst.displayMST();
    mst.verifyConnectivity();
    history.logCommand(tick, "Minimum radar coverage", "-");
    return true;
}
