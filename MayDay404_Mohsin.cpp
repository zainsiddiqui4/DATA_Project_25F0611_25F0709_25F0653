/*
=====================================================================
  MayDay-404 - Console Air Traffic Control Game
  CL2001 Data Structures - Semester Project (BCS 3, Fall 2026)

  FILE 1 of 3 - Muhammad Mohsin Hafeez (25F-0709)
  Module 2   EmergencyLanding  circular queue + min-heap
  Module 4   BSTflight         binary search tree
  Module 5   AVLflight         AVL tree
  Module 7   RadarSweep        BFS (IntQueue) and DFS (IntStack)
  Module 10  Tick simulation (moving, landing, fuel, escalation, crashes)
             Scenario events (spawns, emergencies, war, missing flights)
  Menu options: 04, 05, 06, 13, 15, 17, 18, 19, 22
=====================================================================
*/
#include "MayDay404.h"

// =====================================================================
//  MODULE 2: Landing & Emergency Dispatch (circular queue + min-heap)
// =====================================================================

// two-field comparison: smaller priority number first, then the earlier arrival
bool EmergencyLanding::comesFirst(Flight* a, Flight* b) {
    if (a->priorityLevel != b->priorityLevel) return a->priorityLevel < b->priorityLevel;
    return a->arrivalTick < b->arrivalTick;
}

void EmergencyLanding::swapItems(int i, int j) { Flight* t = heap[i]; heap[i] = heap[j]; heap[j] = t; }

void EmergencyLanding::heapifyUp(int i) {
    while (i > 0 && comesFirst(heap[i], heap[(i - 1) / 2])) {
        swapItems(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

void EmergencyLanding::heapifyDown(int i) {
    while (true) {
        int left = 2 * i + 1, right = 2 * i + 2, best = i;
        if (left < heapCount && comesFirst(heap[left], heap[best])) best = left;
        if (right < heapCount && comesFirst(heap[right], heap[best])) best = right;
        if (best == i) return;
        swapItems(i, best);
        i = best;
    }
}

EmergencyLanding::EmergencyLanding() { clear(); }
void EmergencyLanding::clear() { front = 0; rear = -1; queueCount = 0; heapCount = 0; }

// ---------- queue (first come, first served) ----------
bool EmergencyLanding::enqueueNormal(Flight* f) {
    if (queueCount == MAX_FLIGHTS) return false;
    rear = (rear + 1) % MAX_FLIGHTS;
    queue[rear] = f;
    queueCount++;
    return true;
}

Flight* EmergencyLanding::dequeueNormal() {
    if (queueCount == 0) return nullptr;
    Flight* f = queue[front];
    front = (front + 1) % MAX_FLIGHTS;
    queueCount--;
    return f;
}

Flight* EmergencyLanding::frontNormal() { return queueCount == 0 ? nullptr : queue[front]; }
bool EmergencyLanding::isEmptyNormal() { return queueCount == 0; }

void EmergencyLanding::displayNormalQueue() {
    if (queueCount == 0) cout << "  (empty)" << endl;
    for (int i = 0; i < queueCount; i++) {
        Flight* f = queue[(front + i) % MAX_FLIGHTS];
        cout << "  " << i + 1 << ". " << pad(f->callsign, 8) << "arrived tick " << pad(to_string(f->arrivalTick), 4)
             << "[" << f->currentSector << "] -> " << f->assignedRunway << endl;
    }
}

// ---------- heap (most urgent first) ----------
bool EmergencyLanding::insertEmergency(Flight* f) {
    if (heapCount == MAX_FLIGHTS) return false;
    heap[heapCount] = f;
    heapCount++;
    heapifyUp(heapCount - 1);
    return true;
}

Flight* EmergencyLanding::extractMin() {
    if (heapCount == 0) return nullptr;
    Flight* top = heap[0];
    heapCount--;
    heap[0] = heap[heapCount];
    heapifyDown(0);
    return top;
}

Flight* EmergencyLanding::peekMin() { return heapCount == 0 ? nullptr : heap[0]; }
bool EmergencyLanding::isEmptyHeap() { return heapCount == 0; }

// prints in urgency order using a copy, so the real heap does not change
void EmergencyLanding::displayHeap() {
    if (heapCount == 0) cout << "  (no emergencies waiting)" << endl;
    EmergencyLanding copy;
    for (int i = 0; i < heapCount; i++) copy.insertEmergency(heap[i]);
    for (int n = 1; !copy.isEmptyHeap(); n++) {
        Flight* f = copy.extractMin();
        cout << "  " << n << ". " << pad(f->callsign, 8) << pad(PRIORITY_NAME[f->priorityLevel], 11) << "(level "
             << f->priorityLevel << ", arrived tick " << f->arrivalTick << ")  [" << f->currentSector << "]" << endl;
    }
}

// takes a flight out of the queue and the heap (it landed, was cleared or changed priority)
void EmergencyLanding::removeFlight(Flight* f) {
    int size = queueCount;
    for (int i = 0; i < size; i++) {         // rotate the queue once, leaving this flight out
        Flight* item = dequeueNormal();
        if (item != f) enqueueNormal(item);
    }
    for (int i = 0; i < heapCount; i++) {
        if (heap[i] == f) {                   // last item takes its place, then fix the heap
            heapCount--;
            heap[i] = heap[heapCount];
            if (i < heapCount) { heapifyUp(i); heapifyDown(i); }
            return;
        }
    }
}

// =====================================================================
//  MODULES 4 and 5: BST and AVL tree keyed by callsign
// =====================================================================

// ---- functions shared by both trees ----
TreeNode* newTreeNode(string key, Flight* f) {
    TreeNode* n = new TreeNode;
    n->key = key;
    n->flight = f;
    n->left = n->right = nullptr;
    n->height = 1;
    return n;
}

int treeHeight(TreeNode* n) {
    if (n == nullptr) return 0;
    int l = treeHeight(n->left), r = treeHeight(n->right);
    return 1 + (l > r ? l : r);
}

// smaller keys are on the left, bigger keys on the right
Flight* treeSearch(TreeNode* n, string key) {
    while (n != nullptr && n->key != key) n = (key < n->key) ? n->left : n->right;
    return (n == nullptr) ? nullptr : n->flight;
}

void treeInorder(TreeNode* n, int& number) {
    if (n == nullptr) return;
    treeInorder(n->left, number);
    cout << "  " << pad(to_string(number++) + ".", 4) << pad(n->key, 9);
    if (n->flight != nullptr) cout << pad(n->flight->aircraftType, 17) << "[" << n->flight->currentSector << "]";
    cout << endl;
    treeInorder(n->right, number);
}

void treeDestroy(TreeNode* n) {
    if (n == nullptr) return;
    treeDestroy(n->left);
    treeDestroy(n->right);
    delete n;
}

TreeNode* minNode(TreeNode* n) {
    while (n->left != nullptr) n = n->left;
    return n;
}

// ---------------- MODULE 4: Flight Manifest (BST) ----------------
TreeNode* BSTflight::insertNode(TreeNode* n, string key, Flight* f) {
    if (n == nullptr) return newTreeNode(key, f);
    if (key < n->key) n->left = insertNode(n->left, key, f);
    else if (key > n->key) n->right = insertNode(n->right, key, f);
    return n;
}

TreeNode* BSTflight::removeNode(TreeNode* n, string key) {
    if (n == nullptr) return nullptr;
    if (key < n->key) n->left = removeNode(n->left, key);
    else if (key > n->key) n->right = removeNode(n->right, key);
    else if (n->left == nullptr || n->right == nullptr) {    // zero or one child
        TreeNode* child = (n->left != nullptr) ? n->left : n->right;
        delete n;
        return child;
    }
    else {                                                    // two children: use the in-order successor
        TreeNode* s = minNode(n->right);
        n->key = s->key;
        n->flight = s->flight;
        n->right = removeNode(n->right, s->key);
    }
    return n;
}

BSTflight::BSTflight() { root = nullptr; }
BSTflight::~BSTflight() { destroyTree(); }
void BSTflight::insert(string key, Flight* f) { root = insertNode(root, key, f); }
void BSTflight::remove(string key) { root = removeNode(root, key); }
Flight* BSTflight::search(string key) { return treeSearch(root, key); }
void BSTflight::inorderTraversal() { int n = 1; treeInorder(root, n); }     // alphabetical by callsign
int BSTflight::height() { return treeHeight(root); }
void BSTflight::destroyTree() { treeDestroy(root); root = nullptr; }

// ---------------- MODULE 5: Balanced Flight Index (AVL) ----------------
int AVLflight::h(TreeNode* n) { return (n == nullptr) ? 0 : n->height; }
void AVLflight::update(TreeNode* n) { n->height = 1 + (h(n->left) > h(n->right) ? h(n->left) : h(n->right)); }
int AVLflight::balance(TreeNode* n) { return h(n->left) - h(n->right); }

TreeNode* AVLflight::rotateRight(TreeNode* y) {
    TreeNode* x = y->left;
    y->left = x->right;
    x->right = y;
    update(y);
    update(x);
    rotations++;
    return x;
}

TreeNode* AVLflight::rotateLeft(TreeNode* x) {
    TreeNode* y = x->right;
    x->right = y->left;
    y->left = x;
    update(x);
    update(y);
    rotations++;
    return y;
}

TreeNode* AVLflight::rotateLeftRight(TreeNode* n) { n->left = rotateLeft(n->left); return rotateRight(n); }
TreeNode* AVLflight::rotateRightLeft(TreeNode* n) { n->right = rotateRight(n->right); return rotateLeft(n); }

// does the rotation needed by the 4 cases (LL, LR, RR, RL)
TreeNode* AVLflight::rebalance(TreeNode* n) {
    update(n);
    if (balance(n) > 1) return (balance(n->left) >= 0) ? rotateRight(n) : rotateLeftRight(n);
    if (balance(n) < -1) return (balance(n->right) <= 0) ? rotateLeft(n) : rotateRightLeft(n);
    return n;
}

TreeNode* AVLflight::insertNode(TreeNode* n, string key, Flight* f) {
    if (n == nullptr) return newTreeNode(key, f);
    if (key < n->key) n->left = insertNode(n->left, key, f);
    else if (key > n->key) n->right = insertNode(n->right, key, f);
    else return n;
    return rebalance(n);
}

TreeNode* AVLflight::removeNode(TreeNode* n, string key) {
    if (n == nullptr) return nullptr;
    if (key < n->key) n->left = removeNode(n->left, key);
    else if (key > n->key) n->right = removeNode(n->right, key);
    else if (n->left == nullptr || n->right == nullptr) {
        TreeNode* child = (n->left != nullptr) ? n->left : n->right;
        delete n;
        return child;
    }
    else {
        TreeNode* s = minNode(n->right);
        n->key = s->key;
        n->flight = s->flight;
        n->right = removeNode(n->right, s->key);
    }
    return rebalance(n);
}

AVLflight::AVLflight() { root = nullptr; rotations = 0; }
AVLflight::~AVLflight() { destroyTree(); }
void AVLflight::insert(string key, Flight* f) { root = insertNode(root, key, f); }
void AVLflight::remove(string key) { root = removeNode(root, key); }
Flight* AVLflight::search(string key) { return treeSearch(root, key); }
void AVLflight::inorderTraversal() { int n = 1; treeInorder(root, n); }
int AVLflight::height() { return h(root); }                 // stays about log2(n)
int AVLflight::getRotations() { return rotations; }
void AVLflight::destroyTree() { treeDestroy(root); root = nullptr; rotations = 0; }

// =====================================================================
//  Small structures for BFS and DFS
// =====================================================================

// circular queue of sector numbers (BFS)
IntQueue::IntQueue() { front = 0; rear = -1; size = 0; }
void IntQueue::enqueue(int v) { if (size < MAX_SECTORS) { rear = (rear + 1) % MAX_SECTORS; items[rear] = v; size++; } }
int IntQueue::dequeue() { int v = items[front]; front = (front + 1) % MAX_SECTORS; size--; return v; }
bool IntQueue::isEmpty() { return size == 0; }

// linked list stack of sector numbers (DFS)
IntStack::IntStack() { top = nullptr; }
IntStack::~IntStack() { while (!isEmpty()) pop(); }
void IntStack::push(int v) { StackNode* n = new StackNode; n->value = v; n->next = top; top = n; }
int IntStack::pop() { StackNode* n = top; int v = n->value; top = n->next; delete n; return v; }
bool IntStack::isEmpty() { return top == nullptr; }

// =====================================================================
//  MODULE 7: Radar Sweep (BFS with a queue, DFS with a stack)
// =====================================================================

// BFS: hops[] = distance in hops (-1 = not reached), parent[] = previous sector on the path
void RadarSweep::bfs(int source, int hops[], int parent[]) {
    for (int i = 0; i < MAX_SECTORS; i++) { hops[i] = -1; parent[i] = -1; }
    IntQueue q;
    hops[source] = 0;
    q.enqueue(source);
    while (!q.isEmpty()) {
        int cur = q.dequeue();
        for (AdjNode* n = graph->getNeighbors(cur); n != nullptr; n = n->next) {
            if (hops[n->to] == -1) {
                hops[n->to] = hops[cur] + 1;
                parent[n->to] = cur;
                q.enqueue(n->to);
            }
        }
    }
}

// DFS: fills order[] with the visiting order and returns how many sectors were visited
int RadarSweep::dfs(int source, int order[]) {
    bool visited[MAX_SECTORS] = { false };
    IntStack st;
    st.push(source);
    int count = 0;
    while (!st.isEmpty()) {
        int cur = st.pop();
        if (visited[cur]) continue;
        visited[cur] = true;
        order[count++] = cur;
        int list[MAX_SECTORS], k = 0;                 // push neighbours in reverse so the first is visited first
        for (AdjNode* n = graph->getNeighbors(cur); n != nullptr; n = n->next) list[k++] = n->to;
        for (int i = k - 1; i >= 0; i--) if (!visited[list[i]]) st.push(list[i]);
    }
    return count;
}

RadarSweep::RadarSweep(SpaceGraph* g) { graph = g; }

// prints the sectors level by level and returns how many were visited
int RadarSweep::bfsFrom(int source) {
    int hops[MAX_SECTORS], parent[MAX_SECTORS], visited = 0;
    bfs(source, hops, parent);
    for (int level = 0; level < MAX_SECTORS; level++) {
        string line = "";
        for (int i = 0; i < graph->getSectorCount(); i++)
            if (hops[i] == level) { line += (line == "" ? "" : ", ") + graph->getName(i); visited++; }
        if (line == "") break;
        cout << "  Level " << level << ": " << line << endl;
    }
    return visited;
}

void RadarSweep::sectorsWithinHops(int source, int maxHops) {
    int hops[MAX_SECTORS], parent[MAX_SECTORS];
    bfs(source, hops, parent);
    for (int i = 0; i < graph->getSectorCount(); i++)
        if (hops[i] >= 1 && hops[i] <= maxHops) cout << "  " << hops[i] << " hop(s): " << graph->getName(i) << endl;
}

void RadarSweep::dfsFrom(int source) {
    int order[MAX_SECTORS], count = dfs(source, order);
    for (int i = 0; i < count; i++) cout << "  " << i + 1 << ". " << graph->getName(order[i]) << endl;
}

bool RadarSweep::isReachable(int from, int to) {
    if (from < 0 || to < 0) return false;
    int order[MAX_SECTORS], count = dfs(from, order);
    for (int i = 0; i < count; i++) if (order[i] == to) return true;
    return false;
}

// BFS from the Control Tower to the last known sector; prints the path when found
bool RadarSweep::searchMissingFlight(int lastKnownSector) {
    int tower = graph->findSector("Control Tower");
    if (tower < 0 || lastKnownSector < 0) return false;
    int hops[MAX_SECTORS], parent[MAX_SECTORS];
    bfs(tower, hops, parent);
    if (hops[lastKnownSector] == -1) return false;
    string path = graph->getName(lastKnownSector);
    for (int s = parent[lastKnownSector]; s != -1; s = parent[s]) path = graph->getName(s) + " -> " + path;
    cout << "Path: " << path << endl;
    return true;
}

// =====================================================================
//  MODULE 10 (Mohsin's part): tick simulation and scenario events
// =====================================================================

// ---------------- automatic part of every tick ----------------
// cleared flights move along their route; reaching the runway means landing
void GameEngine::moveFlights() {
    Flight* f = registry.getHead();
    while (f != nullptr && !gameOver) {
        Flight* nextFlight = f->next;     // saved now because f may land and be deleted
        if (f->status == "Cleared") f->ticksToNext--;
        if (f->status == "Cleared" && f->ticksToNext <= 0) {
            string from = f->currentSector;
            f->routeStep++;
            f->currentSector = graph.getName(f->route[f->routeStep]);
            if (f->routeStep == f->routeLength - 1) {
                cout << "  " << f->callsign << " traversed " << from << " -> " << f->currentSector << ". LANDED." << endl;
                landFlight(f);
            }
            else {
                cout << "  " << f->callsign << " moved " << from << " -> " << f->currentSector << endl;
                f->ticksToNext = graph.getWeight(f->route[f->routeStep], f->route[f->routeStep + 1]);
                if (f->ticksToNext == 0 && !startApproach(f, graph.findSector(f->assignedRunway))) {
                    cout << "  " << f->callsign << ": GO AROUND - next corridor disabled, back to holding." << endl;
                    f->status = "Holding";
                    dispatch(f);
                }
            }
        }
        f = nextFlight;
    }
}

void GameEngine::landFlight(Flight* f) {
    string cs = f->callsign, runway = f->assignedRunway;
    bool emergency = f->priorityLevel <= 8;
    removeEverywhere(f);                  // f is deleted here
    landed++;
    history.logCommand(tick, "LANDED on " + runway, cs);
    cout << cs << " landed safely. ";
    gain(rules.landingGain);
    if (emergency) {
        resolved++;
        if (!graph.isEmergencyRunway(graph.findSector(runway))) {
            cout << "Emergency landing on non-emergency runway " << runway << "! ";
            penalty(rules.runwayPenalty);
        }
    }
}

void GameEngine::crash(Flight* f, string reason) {
    crashes++;
    history.logCommand(tick, "CRASHED (" + reason + ")", f->callsign);
    cout << endl;
    border();
    boxLine("*** SQUAWK 7700 - " + f->callsign + " IS DOWN ***");
    boxLine("Reason: " + reason);
    border();
    endGame(false, f->callsign + " crashed (" + reason + ")");
    penalty(rules.crashPenalty);
}

// what happens when an emergency is not handled inside its window
void GameEngine::emergencyFailed(Flight* f) {
    int level = f->priorityLevel;
    if (level == 1) {
        breaches++;
        cout << "*** WAR FAILURE: " << f->callsign << " broke into the Restricted Zone ***" << endl;
        endGame(false, "War failure - " + f->callsign + " was not cleared or intercepted");
    }
    else if (level == 2) {
        hijacks++;
        cout << "*** HIJACK SUCCESSFUL: " << f->callsign << " vanished from radar ***" << endl;
        endGame(false, "Hijack - " + f->callsign + " was not intercepted in time");
        penalty(rules.hijackFail);
    }
    else if (level == 6) {
        cout << "  " << f->callsign << ": medical emergency not landed in time - passenger casualty. ";
        history.logCommand(tick, "PASSENGER CASUALTY", f->callsign);
        penalty(rules.casualtyPenalty);
        setPriority(f, 9);                // the flight still has to land
    }
    else if (level == 5) crash(f, "fuel emergency not landed in time");
    else if (level == 7) crash(f, "weather diversion not rerouted in time");
    else crash(f, "mechanical failure not landed in time");
}

// fuel and escalation of every flight
void GameEngine::checkFlights() {
    Flight* f = registry.getHead();
    while (f != nullptr && !gameOver) {
        Flight* nextFlight = f->next;
        int waited = tick - f->emergencyStart;
        if (f->fuelRemaining <= 0) crash(f, "out of fuel");
        else if (f->priorityLevel <= 8 && waited >= f->window) emergencyFailed(f);
        else if (f->priorityLevel == 9 && f->status == "Holding" && waited >= f->window) {
            setPriority(f, 5);            // held too long: now low on fuel
            announce(f);
            history.logCommand(tick, "HOLDING TOO LONG -> FUEL", f->callsign);
        }
        f = nextFlight;
    }
}

// a missing flight not found in its window breaches the Restricted Zone
void GameEngine::checkMissing() {
    for (MissingFlight* m = missingHead; m != nullptr && !gameOver; m = m->next) {
        if (tick - m->spawnTick >= m->tickWindow) {
            breaches++;
            cout << "*** RESTRICTED ZONE BREACH - HIJACK ALARM: " << m->name << " was never located ***" << endl;
            endGame(false, "Missing flight " + m->name + " breached the Restricted Zone");
        }
    }
}

// ---------------- scenario events ----------------
bool GameEngine::isFlightEvent(string type) {
    return type == "hijack" || type == "fuel" || type == "medical" || type == "weather" || type == "mechanical";
}

// every game is different: the emergency ticks and the flights they hit are shuffled
void GameEngine::shuffleScenario() {
    int oldTicks[MAX_EVENTS], newTicks[MAX_EVENTS], slots = 0;
    for (int i = 0; i < eventCount; i++) {          // distinct ticks of the non-spawn events
        bool seen = (events[i].type == "spawn");
        for (int j = 0; j < slots; j++) if (oldTicks[j] == events[i].tick) seen = true;
        if (!seen) { oldTicks[slots] = newTicks[slots] = events[i].tick; slots++; }
    }
    for (int i = slots - 1; i > 0; i--) {           // Fisher-Yates shuffle
        int j = rand() % (i + 1), t = newTicks[i];
        newTicks[i] = newTicks[j];
        newTicks[j] = t;
    }
    for (int i = 0; i < eventCount; i++) {          // events of one tick move together
        if (events[i].type == "spawn") continue;
        for (int j = 0; j < slots; j++)
            if (events[i].tick == oldTicks[j]) { events[i].tick = newTicks[j]; break; }
    }
    int pos[MAX_EVENTS], n = 0;                     // shuffle which flight each emergency hits
    for (int i = 0; i < eventCount; i++) if (isFlightEvent(events[i].type)) pos[n++] = i;
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        string t = events[pos[i]].target;
        events[pos[i]].target = events[pos[j]].target;
        events[pos[j]].target = t;
    }
}

// civilian flights without an emergency can be hit by an event
bool GameEngine::available(Flight* f) { return f->priorityLevel == 9 && toLower(f->airline) != "nullair"; }

// the flight named in scenario.txt if possible, otherwise a random available flight
Flight* GameEngine::pickTarget(string cs) {
    Flight* named = registry.findFlight(toUpper(cs));
    if (named != nullptr && available(named)) return named;
    int n = 0;
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next) if (available(f)) n++;
    if (n == 0) return nullptr;
    int chosen = rand() % n;
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next)
        if (available(f) && chosen-- == 0) return f;
    return nullptr;
}

// creates and registers a new inbound flight (options 04/05, events, Restricted Zone alarm)
Flight* GameEngine::createArrival(string cs, int priority, int sector) {
    if (sector < 0) sector = randomSector();
    int runway = router.findNearestRunway(sector, priority <= 8);
    if (runway < 0) runway = router.findNearestRunway(sector, false);
    if (sector < 0 || runway < 0) return nullptr;
    bool hostile = (priority == 1);
    Flight* f = new Flight;
    f->callsign = cs;
    f->aircraftType = hostile ? "F-16 Fighting Falcon" : "Airbus A320neo";
    f->airline = hostile ? "NullAir" : "BlackBox";
    f->origin = hostile ? "Hostile" : "BitLand";
    f->destination = hostile ? "Restricted Zone" : "BitLand";
    f->passengerCount = hostile ? 1 : 160;
    f->fuelRemaining = hostile ? 99 : (priority <= 8 ? 8 : 12);
    f->currentSector = graph.getName(sector);
    f->assignedRunway = graph.getName(runway);
    f->priorityLevel = priority;
    if (!registerFlight(f)) { delete f; return nullptr; }
    return f;
}

// moves a waiting flight from the scheduled list into the game (Spawn and War events)
void GameEngine::spawnScheduled(string cs, bool war) {
    cs = toUpper(cs);
    Flight* prev = nullptr;
    Flight* f = scheduledHead;
    while (f != nullptr && f->callsign != cs) { prev = f; f = f->next; }
    if (f == nullptr) { cout << "Scenario: " << cs << " is not waiting in flights.txt - event skipped." << endl; return; }
    if (prev == nullptr) scheduledHead = f->next;      // unlink it from the scheduled list
    else prev->next = f->next;
    if (war) f->priorityLevel = 1;
    if (!registerFlight(f)) { delete f; return; }
    history.logCommand(tick, war ? "EVENT WAR" : "NEW ARRIVAL", cs);
    if (f->priorityLevel == 9) {
        cout << "NEW ARRIVAL: " << cs << " (" << f->aircraftType << ") entered " << f->currentSector << ", planned "
             << f->assignedRunway << ". Pilot: " << registry.getPilotName(cs) << endl;
        return;
    }
    announce(f);
    int bandits = 0;                      // two or more bandits in one sector is a furball
    for (Flight* x = registry.getHead(); x != nullptr; x = x->next)
        if (x->priorityLevel == 1 && x->currentSector == f->currentSector) bandits++;
    if (war && bandits > 1)
        cout << "CRO: \"FURBALL, FURBALL - " << bandits << " bandits in " << f->currentSector << ". One intercept (09) handles all.\"" << endl;
}

string GameEngine::newCallsign() {
    string cs;
    do cs = "BB-" + to_string(100 + rand() % 900); while (callsignInUse(cs));
    return cs;
}

void GameEngine::startFlightEmergency(string target, int level) {
    Flight* f = pickTarget(target);
    if (f != nullptr) setPriority(f, level);
    else {                                // every flight is busy: a new inbound flight brings the emergency
        f = createArrival(newCallsign(), level, -1);
        if (f == nullptr) return;
        cout << "NEW ARRIVAL: " << f->callsign << " entered " << f->currentSector << " with an emergency." << endl;
    }
    announce(f);
    history.logCommand(tick, "EVENT " + PRIORITY_NAME[level], f->callsign);
}

void GameEngine::startMissing(string name) {
    int k = rand() % 4;
    for (int i = 0; i < 4; i++) if (MISSING_NAME[i] == toUpper(name)) k = i;
    if (callsignInUse(MISSING_NAME[k])) return;
    MissingFlight* m = new MissingFlight;
    m->name = MISSING_NAME[k];
    m->lastKnownSector = graph.getName(graph.findSector(MISSING_SECTOR[k]));
    m->tickWindow = MISSING_WINDOW[k];
    m->credThreshold = MISSING_CRED[k];
    m->spawnTick = tick;
    m->next = missingHead;
    missingHead = m;
    cout << endl;
    border();
    boxLine("*** MISSING FLIGHT - SQUAWK 7600 ***");
    boxLine(m->name + " lost radar contact over " + m->lastKnownSector + ".");
    boxLine("BFS search window: " + to_string(m->tickWindow) + " ticks");
    boxLine("Credibility needed: " + to_string(m->credThreshold) + "  (current: " + to_string(credibility) + ")");
    border();
    history.logCommand(tick, "EVENT MISSING", m->name);
}

void GameEngine::processEvents() {
    for (int i = 0; i < eventCount && !gameOver; i++) {
        if (events[i].tick != tick) continue;
        string type = events[i].type, target = events[i].target;
        if (type == "spawn") spawnScheduled(target, false);
        else if (type == "war") spawnScheduled(target, true);
        else if (type == "hijack") startFlightEmergency(target, 2);
        else if (type == "fuel") startFlightEmergency(target, 5);
        else if (type == "medical") startFlightEmergency(target, 6);
        else if (type == "weather") startFlightEmergency(target, 7);
        else if (type == "mechanical") startFlightEmergency(target, 8);
        else if (type == "cyber") startCyber(target);
        else if (type == "missing") startMissing(target);
        else cout << "Scenario: unknown event '" << type << "' skipped." << endl;
    }
}

string GameEngine::clockText() { return two(tick * 30 / 60) + ":" + two(tick * 30 % 60); }

// one tick of automatic simulation (30 simulated seconds)
void GameEngine::advanceTick() {
    tick++;
    cout << endl << "--- TICK " << tick << " / " << rules.maxTicks << "   (time " << clockText() << ") ---" << endl;
    cout << "Simulation advance:" << endl;
    moveFlights();
    if (!gameOver) registry.updateAllFlights();
    if (!gameOver) checkFlights();
    if (!gameOver) checkCyberAlerts();
    if (!gameOver) checkMissing();
    if (!gameOver && tick < rules.maxTicks) processEvents();
}

void GameEngine::displayMissing() {
    for (MissingFlight* m = missingHead; m != nullptr; m = m->next)
        cout << "  MISSING: " << m->name << " last seen " << m->lastKnownSector << " - " << m->tickWindow - (tick - m->spawnTick)
             << " tick(s) left, needs credibility " << m->credThreshold << endl;
}

// ---------------- menu options ----------------

// [04] / [05] quick test arrivals: normal -> queue, emergency -> heap
bool GameEngine::addTestArrival(bool emergency) {
    string cs = toUpper(readLine("New callsign (e.g. BB-777): "));
    if (!newCallsignOk(cs)) return false;
    int priority = 9;
    if (emergency && !askNumber("Emergency (1=War 2=Hijack 5=Fuel 6=Medical 7=Weather 8=Mechanical): ", 1, 8, priority)) return false;
    if (!isArrivalPriority(priority)) { wrongCommand("invalid emergency type"); return false; }
    Flight* f = createArrival(cs, priority, -1);
    if (f == nullptr) { wrongCommand("no sector or runway is available"); return false; }
    if (emergency) announce(f);
    else cout << "NEW ARRIVAL: " << cs << " entered " << f->currentSector << ", planned " << f->assignedRunway << " (landing queue)." << endl;
    history.logCommand(tick, emergency ? "Add emergency arrival" : "Add normal arrival", cs);
    return true;
}

// [06] most urgent emergency first (heap), otherwise the next normal arrival (queue)
bool GameEngine::processNextLanding() {
    Flight* chosen = nullptr;
    Flight* hijacked[MAX_FLIGHTS];
    int skipped = 0;
    while (chosen == nullptr && !landing.isEmptyHeap()) {
        Flight* top = landing.extractMin();
        if (top->priorityLevel == 2) hijacked[skipped++] = top;   // must be intercepted first
        else chosen = top;
    }
    for (int i = 0; i < skipped; i++) landing.insertEmergency(hijacked[i]);
    if (chosen == nullptr) chosen = landing.dequeueNormal();
    if (chosen == nullptr) {
        wrongCommand(skipped > 0 ? "only hijacked flights are waiting - intercept them first (09)" : "no flight is waiting to land");
        return false;
    }
    int source = graph.findSector(chosen->currentSector);
    int runway = graph.findSector(chosen->assignedRunway);
    if (chosen->priorityLevel <= 8) runway = router.findNearestRunway(source, true);
    if (!graph.isRunway(runway) || router.findFastestRoute(source, runway).count < 2) runway = router.findNearestRunway(source, false);
    if (runway < 0 || !startApproach(chosen, runway)) {
        dispatch(chosen);                 // it is still waiting
        wrongCommand(chosen->callsign + " can not reach any runway");
        return false;
    }
    cout << "Next landing: " << chosen->callsign << " (" << PRIORITY_NAME[chosen->priorityLevel] << ")" << endl;
    cout << "CRO: \"" << chosen->callsign << ", cleared for landing " << chosen->assignedRunway << ".\"" << endl;
    cout << pilotOf(chosen) << ": \"Wilco, cleared " << chosen->assignedRunway << ".\"" << endl;
    printVector(chosen);
    if (chosen->priorityLevel == 1) { cout << "Bandit " << chosen->callsign << " forced down. "; warHandled(chosen); }
    history.logCommand(tick, "Process next landing -> " + chosen->assignedRunway, chosen->callsign);
    return true;
}

// [13] queue, heap, cyber alerts and missing flights
void GameEngine::displayPending() {
    cout << "NORMAL LANDING QUEUE (first come, first served)" << endl;
    landing.displayNormalQueue();
    cout << "EMERGENCY HEAP (most urgent first)" << endl;
    landing.displayHeap();
    cout << "CYBER ALERTS" << endl;
    for (CyberAlert* a = alertHead; a != nullptr; a = a->next)
        cout << "  " << a->sector << " - " << CYBER_GROUP[a->group] << " (" << CYBER_MOTIVE[a->group] << "), stage " << a->stage << endl;
    cout << "MISSING FLIGHTS" << endl;
    displayMissing();
}

// [15] registry, BST manifest, hash table stats and command log
void GameEngine::displayRecords() {
    registry.displayAllFlights();
    cout << endl << "FLIGHT MANIFEST (BST in-order = alphabetical)" << endl;
    bst.inorderTraversal();
    cout << endl;
    registry.displayHashStats();
    cout << endl << "COMMAND LOG (last 8, newest first)" << endl;
    history.displayHistory(8);
}

// [17] BFS radar sweep
bool GameEngine::bfsSweep() {
    int source = askSector("Source sector (Enter = Control Tower): ", "Control Tower");
    if (source < 0) return false;
    cout << "BFS RADAR SWEEP from " << graph.getName(source) << endl;
    int visited = radar.bfsFrom(source);
    cout << "Sectors visited: " << visited << " of " << graph.getSectorCount() << endl;
    cout << "Sectors within 2 hops of the Control Tower:" << endl;
    radar.sectorsWithinHops(graph.findSector("Control Tower"), 2);
    history.logCommand(tick, "BFS radar sweep", graph.getName(source));
    return true;
}

// [18] DFS traversal and the reachability checks from the manual
bool GameEngine::dfsTraversal() {
    int source = askSector("Source sector (Enter = Alpha Tree): ", "Alpha Tree");
    if (source < 0) return false;
    cout << "DFS TRAVERSAL from " << graph.getName(source) << endl;
    radar.dfsFrom(source);
    int runway27 = graph.findSector("Runway 27"), zone = graph.findSector("Restricted Zone");
    cout << "Is Runway 27 reachable from Alpha Tree? "
         << (runway27 < 0 ? "NO - Runway 27 does not exist in this airspace." : (radar.isReachable(graph.findSector("Alpha Tree"), runway27) ? "YES" : "NO")) << endl;
    cout << "Path from " << graph.getName(source) << " to the Restricted Zone? " << (radar.isReachable(source, zone) ? "YES" : "NO") << endl;
    for (MissingFlight* m = missingHead; m != nullptr; m = m->next)
        cout << "Path from " << m->name << "'s last known sector (" << m->lastKnownSector << ") to the Restricted Zone? "
             << (radar.isReachable(graph.findSector(m->lastKnownSector), zone) ? "YES" : "NO") << endl;
    history.logCommand(tick, "DFS traversal", graph.getName(source));
    return true;
}

// [19] BFS search for a missing flight
bool GameEngine::searchMissing() {
    if (missingHead == nullptr) { wrongCommand("no flight is missing right now"); return false; }
    displayMissing();
    string name = toUpper(readLine("Flight name (Enter = first in the list): "));
    MissingFlight* prev = nullptr;
    MissingFlight* m = missingHead;
    while (name != "" && m != nullptr && m->name != name) { prev = m; m = m->next; }
    if (m == nullptr) { wrongCommand("'" + name + "' is not a missing flight"); return false; }
    if (credibility < m->credThreshold) {
        wrongCommand("credibility " + to_string(credibility) + " is below the " + to_string(m->credThreshold) + " needed for " + m->name);
        return false;
    }
    cout << "Last known sector: " << m->lastKnownSector << endl << "Running BFS from Control Tower..." << endl;
    if (!radar.searchMissingFlight(graph.findSector(m->lastKnownSector))) {
        cout << "No radar path to " << m->lastKnownSector << " - search failed this time." << endl;
        history.logCommand(tick, "Missing search failed", m->name);
        return true;                          // the search still used an action
    }
    string flightName = m->name;
    bool inZone = (m->lastKnownSector == "Restricted Zone");
    if (prev == nullptr) missingHead = m->next;
    else prev->next = m->next;
    delete m;
    missingFound++;
    resolved++;
    cout << "Flight " << flightName << " located. ";
    gain(rules.missingGain);
    history.logCommand(tick, "Missing flight located", flightName);
    if (inZone) {                             // found inside the Restricted Zone: hijack-style alarm
        Flight* f = createArrival(flightName, 2, graph.findSector("Restricted Zone"));
        if (f != nullptr) { cout << "HIJACK-STYLE ALARM: " << flightName << " was found inside the Restricted Zone!" << endl; announce(f); }
    }
    return true;
}

// [22] 15 callsigns in alphabetical order go into a BST and an AVL tree
void GameEngine::compareTrees() {
    cout << "LIVE INDEX: " << registry.getFlightCount() << " flight(s) -> BST height " << bst.height() << ", AVL height " << avl.height() << endl;
    avl.inorderTraversal();
    BSTflight demoBst;
    AVLflight demoAvl;
    cout << endl << "DEMO: 15 callsigns inserted in alphabetical order: BB-101 ... BB-115" << endl;
    for (int i = 101; i <= 115; i++) {
        demoBst.insert("BB-" + to_string(i), nullptr);
        demoAvl.insert("BB-" + to_string(i), nullptr);
    }
    cout << "  BST height: " << demoBst.height() << "   (it became a straight line, like a linked list)" << endl;
    cout << "  AVL height: " << demoAvl.height() << "   (" << demoAvl.getRotations() << " rotations kept it balanced)" << endl;
}
