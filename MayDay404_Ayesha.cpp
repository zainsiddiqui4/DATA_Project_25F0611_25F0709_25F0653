/*
=====================================================================
  MayDay-404 - Console Air Traffic Control Game
  CL2001 Data Structures - Semester Project (BCS 3, Fall 2026)

  FILE 3 of 3 - Ayesha Sarwar (25F-0563)
  Module 1   Registration      singly linked list + hash table (linear probing)
  Module 3   CommandHistory    doubly linked list + stack (undo)
  Module 10  GameEngine core   game loop, menus, credibility rules, radar display,
                               win/lose screen, leaderboard save, main()
  Menu options: 01, 02, 03, 09, 10, 12, 14, 23, 24
=====================================================================
*/
#include "MayDay404.h"

// =====================================================================
//  MODULE 1: Aircraft and Crew Registry (linked lists + hash table)
// =====================================================================

// hash function: the callsign is read as a number in base 31, then mod table size
int HashTable::hashOf(string key) {
    int h = 0;
    for (int i = 0; i < (int)key.length(); i++) h = (h * 31 + (unsigned char)key[i]) % HASH_SIZE;
    return h;
}

// slot of a key or -1. Linear probing: try the next slot until an empty one.
int HashTable::slotOf(string key) {
    int i = hashOf(key);
    for (int tries = 0; tries < HASH_SIZE && state[i] != 0; tries++) {
        if (state[i] == 1 && keys[i] == key) return i;
        i = (i + 1) % HASH_SIZE;
    }
    return -1;
}

HashTable::HashTable() { clear(); }

void HashTable::clear() {
    for (int i = 0; i < HASH_SIZE; i++) { state[i] = 0; values[i] = nullptr; }
    count = collisions = longestProbe = 0;
}

bool HashTable::insert(string key, Flight* flight) {
    if (count >= HASH_SIZE - 1 || slotOf(key) != -1) return false;
    int i = hashOf(key), probes = 1;
    while (state[i] == 1) {              // collision: move to the next slot
        collisions++;
        probes++;
        i = (i + 1) % HASH_SIZE;
    }
    keys[i] = key;
    values[i] = flight;
    state[i] = 1;
    count++;
    if (probes > longestProbe) longestProbe = probes;
    return true;
}

Flight* HashTable::find(string key) {
    int i = slotOf(key);
    return (i == -1) ? nullptr : values[i];
}

// a tombstone is left so that later searches do not stop too early
bool HashTable::remove(string key) {
    int i = slotOf(key);
    if (i == -1) return false;
    state[i] = 2;
    values[i] = nullptr;
    count--;
    return true;
}

void HashTable::displayStats() {
    cout << "HASH TABLE: size " << HASH_SIZE << " (prime) | flights " << count << " | load factor "
         << (double)count / HASH_SIZE << " | collisions " << collisions << " | longest probe " << longestProbe << endl;
}

Registration::Registration() { head = tail = nullptr; crewHead = crewTail = nullptr; flightCount = 0; }
Registration::~Registration() { clearAll(); }

void Registration::clearAll() {
    while (head != nullptr) { Flight* n = head->next; delete head; head = n; }
    while (crewHead != nullptr) { CrewMember* n = crewHead->next; delete crewHead; crewHead = n; }
    tail = nullptr;
    crewTail = nullptr;
    flightCount = 0;
    table.clear();
}

// adds a flight at the tail of the list and into the hash table
bool Registration::addFlight(Flight* f) {
    if (!table.insert(f->callsign, f)) return false;
    f->next = nullptr;
    if (head == nullptr) head = f;
    else tail->next = f;
    tail = f;
    flightCount++;
    return true;
}

// removes a flight from the list and the hash table, then frees it
bool Registration::removeFlight(string callsign) {
    Flight* prev = nullptr;
    Flight* cur = head;
    while (cur != nullptr && cur->callsign != callsign) { prev = cur; cur = cur->next; }
    if (cur == nullptr) return false;
    if (prev == nullptr) head = cur->next;
    else prev->next = cur->next;
    if (cur == tail) tail = prev;
    table.remove(callsign);
    delete cur;
    flightCount--;
    return true;
}

// called every tick: each flight burns one tick of fuel
void Registration::updateAllFlights() {
    for (Flight* f = head; f != nullptr; f = f->next) {
        cout << "  " << f->callsign << " fuel " << two(f->fuelRemaining) << " -> " << two(f->fuelRemaining - 1) << endl;
        f->fuelRemaining--;
    }
}

Flight* Registration::findFlight(string callsign) { return table.find(callsign); }
Flight* Registration::getHead() { return head; }
int Registration::getFlightCount() { return flightCount; }

// captain / pilot of a flight, taken from the crew list
string Registration::getPilotName(string callsign) {
    string other = "Unknown pilot";
    for (CrewMember* c = crewHead; c != nullptr; c = c->next) {
        if (c->assignedCallsign != callsign) continue;
        string role = toLower(c->role);
        if (role.find("captain") != string::npos || role == "pilot") return c->name;
        if (other == "Unknown pilot") other = c->name;
    }
    return other;
}

// one radar line
void Registration::printFlightLine(Flight* f) {
    cout << "  " << pad(f->callsign, 8) << pad(f->aircraftType, 17) << pad("[" + f->currentSector + "]", 24)
         << "-> " << pad(f->assignedRunway, 18) << "Fuel " << pad(to_string(f->fuelRemaining), 3)
         << pad(PRIORITY_NAME[f->priorityLevel], 11) << pad(f->status, 8) << " " << getPilotName(f->callsign) << endl;
}

void Registration::displayAllFlights() {
    cout << "FLIGHT REGISTRY (linked list order) - " << flightCount << " flight(s)" << endl;
    for (Flight* f = head; f != nullptr; f = f->next) printFlightLine(f);
}

bool Registration::crewIdExists(string id) {
    for (CrewMember* c = crewHead; c != nullptr; c = c->next)
        if (c->employeeID == id) return true;
    return false;
}

// adds a crew member at the end of the crew list
bool Registration::addCrew(CrewMember* c) {
    if (crewIdExists(c->employeeID)) return false;
    c->next = nullptr;
    if (crewHead == nullptr) crewHead = c;
    else crewTail->next = c;
    crewTail = c;
    return true;
}

// prints all crew (callsign "" = everyone) or only the crew of one flight
void Registration::displayCrew(string callsign) {
    for (CrewMember* c = crewHead; c != nullptr; c = c->next)
        if (callsign == "" || c->assignedCallsign == callsign)
            cout << "  " << pad(c->employeeID, 8) << pad(c->name, 24) << pad(c->role, 22) << c->assignedCallsign << endl;
}
void Registration::displayAllCrew() { cout << "CREW RECORDS" << endl; displayCrew(""); }

void Registration::displayHashStats() { table.displayStats(); }

// =====================================================================
//  MODULE 3: Command History & Undo (doubly linked list + stack)
// =====================================================================
Snapshot::Snapshot() {
    commandNumber = priority = emergencyStart = window = 0;
    alertGroup = alertWindow = alertStart = alertStage = 0;
    credGained = resolvedGained = 0;
    next = nullptr;
}

CommandHistory::CommandHistory() { head = tail = nullptr; top = nullptr; counter = 0; }
CommandHistory::~CommandHistory() { clear(); }

void CommandHistory::clear() {
    while (head != nullptr) { CommandNode* n = head->next; delete head; head = n; }
    while (top != nullptr) { Snapshot* n = top->next; delete top; top = n; }
    tail = nullptr;
    counter = 0;
}

int CommandHistory::newCommandNumber() { return ++counter; }

// appends a command at the end of the doubly linked list
void CommandHistory::logCommand(int tick, string action, string target) {
    CommandNode* node = new CommandNode;
    node->tick = tick;
    node->action = action;
    node->target = target;
    node->next = nullptr;
    node->prev = tail;
    if (tail == nullptr) head = node;
    else tail->next = node;
    tail = node;
}

void CommandHistory::pushSnapshot(Snapshot* priorState) { priorState->next = top; top = priorState; }

Snapshot* CommandHistory::popSnapshot() {
    if (top == nullptr) return nullptr;
    Snapshot* s = top;
    top = top->next;
    return s;
}

Snapshot* CommandHistory::peekSnapshot() { return top; }
bool CommandHistory::isStackEmpty() { return top == nullptr; }

// last "count" commands, newest first (walks backwards with prev)
void CommandHistory::displayHistory(int count) {
    if (tail == nullptr) cout << "  (no commands yet)" << endl;
    CommandNode* n = tail;
    for (int i = 0; i < count && n != nullptr; i++, n = n->prev)
        cout << "  Tick " << pad(to_string(n->tick), 3) << "| " << pad(n->action, 34) << "| " << n->target << endl;
}

void CommandHistory::displayLastCommand() {
    if (tail == nullptr) cout << "(none)" << endl;
    else cout << "Tick " << tail->tick << " - " << tail->action << " - " << tail->target << endl;
}

// =====================================================================
//  MODULE 10 (Ayesha's part): game loop, menus, credibility rules,
//  radar display, win/lose screen and leaderboard save
// =====================================================================
GameEngine::GameEngine() : radar(&graph), router(&graph), mst(&graph) {
    scheduledHead = nullptr;
    missingHead = nullptr;
    alertHead = nullptr;
    menuCount = 0;
    resetGame();
}

GameEngine::~GameEngine() { resetGame(); }

// ---------------- score helpers ----------------
void GameEngine::endGame(bool won, string cause) {
    if (gameOver) return;                 // only the first reason is kept
    gameOver = true;
    playerWon = won;
    failureCause = cause;
}

// an active cyber alert makes every penalty 5 points bigger
void GameEngine::penalty(int amount) {
    if (alertHead != nullptr) amount += 5;
    credibility -= amount;
    if (credibility < 0) credibility = 0;
    cout << "Credibility -" << amount << " -> " << credibility << "." << endl;
    if (credibility == 0) endGame(false, "Credibility reached zero");
}

// returns how much was really added (credibility stops at 200)
int GameEngine::gain(int amount) {
    int before = credibility;
    credibility = (credibility + amount > MAX_CRED) ? MAX_CRED : credibility + amount;
    cout << "Credibility +" << amount << " -> " << credibility << "." << endl;
    return credibility - before;
}

void GameEngine::wrongCommand(string reason) {
    cout << "[Wrong command] " << reason << endl;
    penalty(rules.wrongPenalty);
}

// ---------------- keeping all structures in sync ----------------
// a waiting flight goes into the queue (normal) or the heap (emergency)
void GameEngine::dispatch(Flight* f) {
    if (f->status != "Holding") return;
    if (f->priorityLevel == 9) landing.enqueueNormal(f);
    else landing.insertEmergency(f);
}

// gives a flight a priority level and restarts its escalation timer
void GameEngine::setPriority(Flight* f, int level) {
    f->priorityLevel = level;
    f->emergencyStart = tick;
    f->window = WINDOW[level];
    if (level == 2) {                     // a random hijacker group takes the flight
        f->threatIndex = rand() % 3;
        f->window = HIJACK_WINDOW[f->threatIndex];
        if (f->status == "Cleared") { f->status = "Holding"; f->routeLength = 0; }
    }
    landing.removeFlight(f);
    dispatch(f);
}

// a new flight goes into the list, hash table, BST, AVL and the queue / heap
bool GameEngine::registerFlight(Flight* f) {
    f->arrivalTick = tick;
    f->status = "Holding";
    if (!registry.addFlight(f)) return false;
    bst.insert(f->callsign, f);
    avl.insert(f->callsign, f);
    setPriority(f, f->priorityLevel);
    return true;
}

// removes a flight from every structure and frees its memory
void GameEngine::removeEverywhere(Flight* f) {
    string cs = f->callsign;
    landing.removeFlight(f);
    bst.remove(cs);
    avl.remove(cs);
    registry.removeFlight(cs);
}

string GameEngine::pilotOf(Flight* f) { return registry.getPilotName(f->callsign) + " (" + f->callsign + ")"; }

bool GameEngine::callsignInUse(string cs) {
    if (registry.findFlight(cs) != nullptr) return true;
    for (Flight* s = scheduledHead; s != nullptr; s = s->next) if (s->callsign == cs) return true;
    for (MissingFlight* m = missingHead; m != nullptr; m = m->next) if (m->name == cs) return true;
    return false;
}

// random sector where a new flight can appear (not a runway, not the Restricted Zone)
int GameEngine::randomSector() {
    int list[MAX_SECTORS], n = 0;
    for (int i = 0; i < graph.getSectorCount(); i++)
        if (!graph.isRunway(i) && i != graph.findSector("Restricted Zone")) list[n++] = i;
    return (n == 0) ? -1 : list[rand() % n];
}

int GameEngine::pendingEmergencies() {
    int n = 0;
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next) if (f->priorityLevel <= 8) n++;
    for (CyberAlert* a = alertHead; a != nullptr; a = a->next) n++;
    for (MissingFlight* m = missingHead; m != nullptr; m = m->next) n++;
    return n;
}

// ---------------- input helpers (a bad answer is a wrong command) ----------------
Flight* GameEngine::askFlight() {
    string cs = toUpper(readLine("Callsign: "));
    Flight* f = registry.findFlight(cs);
    if (f == nullptr) wrongCommand("flight '" + cs + "' does not exist");
    return f;
}

int GameEngine::askRunway(string prompt) {
    string text = readLine(prompt);
    int r = graph.findSector(text);
    if (r < 0 || !graph.isRunway(r)) { wrongCommand("runway '" + text + "' does not exist"); return -1; }
    return r;
}

int GameEngine::askSector(string prompt, string defaultName) {
    string text = readLine(prompt);
    int s = graph.findSector(text == "" ? defaultName : text);
    if (s < 0) wrongCommand("sector '" + text + "' does not exist");
    return s;
}

bool GameEngine::askText(string prompt, string& text) {
    text = readLine(prompt);
    if (text != "" && text.find('|') == string::npos) return true;
    wrongCommand("this field can not be empty or contain |");
    return false;
}

bool GameEngine::askNumber(string prompt, int low, int high, int& n) {
    if (toInt(readLine(prompt), n) && n >= low && n <= high) return true;
    wrongCommand("enter a number from " + to_string(low) + " to " + to_string(high));
    return false;
}

bool GameEngine::newCallsignOk(string cs) {
    if (!isCode(cs)) { wrongCommand("a callsign needs 2-10 characters without spaces"); return false; }
    if (callsignInUse(cs)) { wrongCommand("callsign " + cs + " is already in use"); return false; }
    return true;
}

// copies a flight's state before a command changes it (for undo)
Snapshot* GameEngine::snapshotOf(Flight* f, string action, int commandNumber) {
    Snapshot* s = new Snapshot;
    s->commandNumber = commandNumber;
    s->action = action;
    s->callsign = f->callsign;
    s->runway = f->assignedRunway;
    s->sector = f->currentSector;
    s->status = f->status;
    s->priority = f->priorityLevel;
    s->emergencyStart = f->emergencyStart;
    s->window = f->window;
    return s;
}

// radio call box for a flight emergency
void GameEngine::announce(Flight* f) {
    const string headers[10] = { "", "*** CHECK SIX - WAR EVENT ***", "*** MAYDAY MAYDAY MAYDAY ***", "", "",
        "*** PAN-PAN PAN-PAN PAN-PAN ***", "*** MAYDAY MAYDAY MAYDAY ***", "*** PAN-PAN PAN-PAN PAN-PAN ***", "*** MAYDAY MAYDAY MAYDAY ***", "" };
    const string calls[10] = { "", "Hostile intent, BANDIT confirmed.", "Suspected hijack, squawking 7500.", "", "",
        "Bingo fuel, requesting immediate landing.", "Medical emergency on board.", "Severe weather, request reroute (08).",
        "Engine failure, requesting immediate landing.", "" };
    int level = f->priorityLevel;
    cout << endl;
    border();
    boxLine(headers[level]);
    boxLine(f->callsign + " (" + f->aircraftType + ") over " + f->currentSector);
    boxLine("\"" + calls[level] + "\"");
    if (level == 2) boxLine("THREAT:    " + HIJACK_GROUP[f->threatIndex] + " (" + HIJACK_MOTIVE[f->threatIndex] + " motive)");
    boxLine("PRIORITY:  " + PRIORITY_NAME[level] + " (Level " + to_string(level) + ")   WINDOW: " + to_string(f->window) + " ticks");
    border();
}

// ---------------- display ----------------
void GameEngine::displayState() {
    cout << endl;
    border();
    boxLine("TICK " + to_string(tick) + " / " + to_string(rules.maxTicks) + "   |   Time: " + clockText()
            + "   |   Actions: " + to_string(actionsLeft) + "/" + to_string(ACTIONS));
    border();
    boxLine("CRO: " + croName + "     Credibility: " + to_string(credibility));
    boxLine("Active Flights: " + to_string(registry.getFlightCount()) + "     Pending Emergencies: " + to_string(pendingEmergencies()));
    boxLine(string("Control Tower: ") + (towerDegraded ? "DEGRADED (routing costs 2 actions)" : "ONLINE"));
    border();
    cout << "RADAR" << endl;
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next) registry.printFlightLine(f);
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next) {
        if (f->fuelRemaining <= 3) cout << "  FUEL WARNING: " << f->callsign << " has " << f->fuelRemaining << " tick(s) of fuel left!" << endl;
        if (f->priorityLevel <= 8)
            cout << "  ALERT: " << pad(f->callsign, 8) << pad(PRIORITY_NAME[f->priorityLevel], 11)
                 << (f->priorityLevel == 2 ? "(" + HIJACK_GROUP[f->threatIndex] + ") " : "")
                 << "fails in " << f->window - (tick - f->emergencyStart) << " tick(s)" << endl;
    }
    const string stageText[3] = { " - corridor lost when the window ends", " - corridor lost, tower degrades next tick", " - TOWER DEGRADED, breach next tick" };
    for (CyberAlert* a = alertHead; a != nullptr; a = a->next)
        cout << "  CYBER: " << a->sector << " attacked by " << CYBER_GROUP[a->group] << stageText[a->stage]
             << (a->stage == 0 ? " (" + to_string(a->window - (tick - a->startTick)) + " tick(s) left)" : "") << endl;
    displayMissing();
    cout << "Last command: ";
    history.displayLastCommand();
    cout << endl;
    for (int i = 0; i < menuCount; i++) cout << menuLines[i] << endl;
}

// ---------------- game menu options ----------------
// [01] register an aircraft with all its details
bool GameEngine::registerAircraft() {
    string cs = toUpper(readLine("Callsign (e.g. BB-500): ")), type, airline, from, to;
    int passengers, fuel, priority;
    if (!newCallsignOk(cs) || !askText("Aircraft type: ", type) || !askText("Airline: ", airline) || !askText("From: ", from)
        || !askText("To: ", to) || !askNumber("Passengers: ", 0, 1000, passengers) || !askNumber("Fuel (ticks): ", 1, 99, fuel)) return false;
    int sector = askSector("Current sector: ", "");
    if (sector < 0) return false;
    if (graph.isRunway(sector)) { wrongCommand("a flight can not start on a runway"); return false; }
    int runway = askRunway("Assigned runway: ");
    if (runway < 0 || !askNumber("Priority (1=War 2=Hijack 5=Fuel 6=Medical 7=Weather 8=Mechanical 9=Normal): ", 1, 9, priority)) return false;
    if (!isArrivalPriority(priority)) { wrongCommand("3 and 4 are not arrival priorities"); return false; }
    Flight* f = new Flight;
    f->callsign = cs; f->aircraftType = type; f->airline = airline; f->origin = from; f->destination = to;
    f->passengerCount = passengers; f->fuelRemaining = fuel; f->priorityLevel = priority;
    f->currentSector = graph.getName(sector);
    f->assignedRunway = graph.getName(runway);
    if (!registerFlight(f)) { delete f; wrongCommand("the registry is full"); return false; }
    cout << cs << " registered (list, hash table, BST, AVL and landing " << (priority == 9 ? "queue" : "heap") << ")." << endl;
    if (priority <= 8) announce(f);
    history.logCommand(tick, "Register aircraft", cs);
    return true;
}

// [02] register a crew member for an active flight
bool GameEngine::registerCrew() {
    string id = toUpper(readLine("Employee ID (e.g. EBB70): ")), name;
    if (!isCode(id)) { wrongCommand("an employee ID needs 2-10 characters without spaces"); return false; }
    if (registry.crewIdExists(id)) { wrongCommand("employee ID " + id + " already exists"); return false; }
    int role;
    if (!askText("Name: ", name) || !askNumber("Role (1=Pilot  2=Co-Pilot  3=Cabin Crew): ", 1, 3, role)) return false;
    string cs = toUpper(readLine("Assigned callsign: "));
    if (registry.findFlight(cs) == nullptr) { wrongCommand("flight '" + cs + "' does not exist"); return false; }
    const string roles[4] = { "", "Pilot", "Co-Pilot", "Cabin Crew" };
    CrewMember* c = new CrewMember;
    c->employeeID = id; c->name = name; c->role = roles[role]; c->assignedCallsign = cs;
    registry.addCrew(c);
    cout << name << " (" << roles[role] << ") added to the crew of " << cs << "." << endl;
    history.logCommand(tick, "Register crew " + id, cs);
    return true;
}

// [03] search a flight with the hash table
bool GameEngine::searchFlight() {
    Flight* f = askFlight();
    if (f == nullptr) return false;
    cout << "FLIGHT " << f->callsign << " (found with the hash table)" << endl;
    cout << "  Aircraft  : " << f->aircraftType << " - " << f->airline << ", " << f->origin << " -> " << f->destination << endl;
    cout << "  Passengers: " << f->passengerCount << "   Fuel: " << f->fuelRemaining << " tick(s)" << endl;
    cout << "  Position  : " << f->currentSector << " -> " << f->assignedRunway << " (" << f->status << ")" << endl;
    cout << "  Priority  : " << PRIORITY_NAME[f->priorityLevel] << " (level " << f->priorityLevel << "), arrived tick " << f->arrivalTick << endl;
    cout << "  Crew:" << endl;
    registry.displayCrew(f->callsign);
    cout << "  Also found by BST search: " << (bst.search(f->callsign) == f ? "yes" : "no")
         << "   AVL search: " << (avl.search(f->callsign) == f ? "yes" : "no") << endl;
    history.logCommand(tick, "Search flight", f->callsign);
    return true;
}

// a cleared or intercepted war aircraft returns to normal flow (+30)
int GameEngine::warHandled(Flight* f) {
    setPriority(f, 9);
    resolved++;
    return gain(rules.warGain);
}

// [09] intercept a hijack, or every war aircraft in the same sector at once (furball)
bool GameEngine::interceptAircraft() {
    Flight* f = askFlight();
    if (f == nullptr) return false;
    if (f->priorityLevel > 2) { wrongCommand("there is no hijack or hostile threat on " + f->callsign); return false; }
    int cmd = history.newCommandNumber();
    Snapshot* last = nullptr;
    if (f->priorityLevel == 2) {
        last = snapshotOf(f, "INTERCEPT", cmd);
        history.pushSnapshot(last);
        cout << "Intercept team dispatched to " << f->currentSector << ". HIJACK countered. ";
        setPriority(f, 9);
        last->credGained = gain(rules.hijackGain);
    }
    else {
        string sector = f->currentSector;
        int bandits = 0;
        for (Flight* x = registry.getHead(); x != nullptr; x = x->next) {
            if (x->priorityLevel != 1 || x->currentSector != sector) continue;
            last = snapshotOf(x, "INTERCEPT", cmd);
            history.pushSnapshot(last);
            cout << x->callsign << ": \"Tally, breaking off.\"" << endl;
            setPriority(x, 9);
            bandits++;
        }
        cout << (bandits > 1 ? "FURBALL countered - " + to_string(bandits) + " bandits intercepted in one action. " : "Bandit intercepted. ");
        last->credGained = gain(rules.warGain);
    }
    resolved++;
    last->resolvedGained = 1;
    history.logCommand(tick, "Intercept aircraft", f->callsign);
    return true;
}

// [10] raise a flight's priority (it moves from the queue into the heap)
bool GameEngine::escalatePriority() {
    Flight* f = askFlight();
    if (f == nullptr) return false;
    if (f->priorityLevel <= 2) { wrongCommand(f->callsign + " is already a " + PRIORITY_NAME[f->priorityLevel] + " threat"); return false; }
    cout << f->callsign << " is " << PRIORITY_NAME[f->priorityLevel] << "." << endl;
    int level;
    if (!askNumber("Escalate to (5=Fuel 6=Medical 7=Weather 8=Mechanical): ", 5, 8, level)) return false;
    if (level >= f->priorityLevel) { wrongCommand("the new level must be more urgent than " + PRIORITY_NAME[f->priorityLevel]); return false; }
    history.pushSnapshot(snapshotOf(f, "ESCALATE", history.newCommandNumber()));
    setPriority(f, level);
    announce(f);
    history.logCommand(tick, "Escalate to " + PRIORITY_NAME[level], f->callsign);
    return true;
}

// puts a flight (or a cyber alert) back to the state saved in a snapshot
bool GameEngine::restore(Snapshot* s) {
    if (s->action == "COUNTER") {
        CyberAlert* a = new CyberAlert;
        a->sector = s->callsign;
        a->group = s->alertGroup;
        a->window = s->alertWindow;
        a->startTick = s->alertStart;
        a->stage = s->alertStage;
        a->disabledCorridor = s->alertCorridor;
        a->next = alertHead;
        alertHead = a;
        if (a->stage == 2) towerDegraded = true;
        return true;
    }
    Flight* f = registry.findFlight(s->callsign);
    if (f == nullptr) return false;           // it has already landed
    landing.removeFlight(f);
    f->assignedRunway = s->runway;
    f->currentSector = s->sector;
    f->status = s->status;
    f->priorityLevel = s->priority;
    f->emergencyStart = s->emergencyStart;
    f->window = s->window;
    if (f->status == "Cleared" && !startApproach(f, graph.findSector(f->assignedRunway))) f->status = "Holding";
    dispatch(f);
    return true;
}

// [12] undo the last status-changing command (pops the stack)
bool GameEngine::undo() {
    cout << "Recent commands (newest first):" << endl;
    history.displayHistory(5);
    if (history.isStackEmpty()) { wrongCommand("there is no command to undo"); return false; }
    Snapshot* s = history.popSnapshot();
    int cmd = s->commandNumber, restored = 0;
    string action = s->action, target = s->callsign;
    while (s != nullptr) {                    // one command can have several snapshots (furball)
        if (restore(s)) {
            restored++;
            credibility -= s->credGained;
            resolved -= s->resolvedGained;
        }
        else cout << "  " << s->callsign << " has already landed - it can not be restored." << endl;
        delete s;
        s = (!history.isStackEmpty() && history.peekSnapshot()->commandNumber == cmd) ? history.popSnapshot() : nullptr;
    }
    if (restored == 0) { wrongCommand("undo failed"); return false; }
    if (credibility < 0) credibility = 0;
    cout << "UNDO: " << action << " on " << target << " reversed. Credibility is now " << credibility << "." << endl;
    history.logCommand(tick, "UNDO " + action, target);
    if (credibility == 0) endGame(false, "Credibility reached zero");
    return true;
}

// runs one menu choice; returns true when the turn ends
// [14] crew records, [23] end turn and [24] exit are handled here
bool GameEngine::handleChoice(string choice) {
    int option;
    if (choice == "") return false;
    if (!toInt(choice, option) || option < 1 || option > 24) { wrongCommand("invalid menu choice '" + choice + "'"); return false; }
    switch (option) {                         // free options: they do not use an action
    case 13: displayPending(); return false;
    case 14: registry.displayAllCrew(); return false;
    case 15: displayRecords(); return false;
    case 16: showAirspace(); return false;
    case 22: compareTrees(); return false;
    case 23: cout << "[End Turn - advancing to next tick]" << endl; return true;
    case 24: endGame(false, "CRO left the mission (Exit to Main Menu)"); return true;
    }
    int cost = (towerDegraded && (option == 6 || option == 7 || option == 8 || option == 20)) ? 2 : 1;
    if (actionsLeft < cost) { cout << "Not enough actions left: the degraded tower needs 2 actions for routing." << endl; return false; }
    bool done = false;
    switch (option) {
    case 1: done = registerAircraft(); break;
    case 2: done = registerCrew(); break;
    case 3: done = searchFlight(); break;
    case 4: done = addTestArrival(false); break;
    case 5: done = addTestArrival(true); break;
    case 6: done = processNextLanding(); break;
    case 7: done = clearFlight(); break;
    case 8: done = rerouteFlight(); break;
    case 9: done = interceptAircraft(); break;
    case 10: done = escalatePriority(); break;
    case 11: done = counterCyber(); break;
    case 12: done = undo(); break;
    case 17: done = bfsSweep(); break;
    case 18: done = dfsTraversal(); break;
    case 19: done = searchMissing(); break;
    case 20: done = fastestRoute(); break;
    case 21: done = radarCoverage(); break;
    }
    if (done) actionsLeft -= cost;
    return false;
}

// ---------------- starting and ending a game ----------------
// frees everything from the last game and resets the counters
void GameEngine::resetGame() {
    bst.destroyTree();
    avl.destroyTree();
    landing.clear();
    history.clear();
    registry.clearAll();
    graph.clear();
    while (scheduledHead != nullptr) { Flight* n = scheduledHead->next; delete scheduledHead; scheduledHead = n; }
    while (missingHead != nullptr) { MissingFlight* n = missingHead->next; delete missingHead; missingHead = n; }
    while (alertHead != nullptr) { CyberAlert* n = alertHead->next; delete alertHead; alertHead = n; }
    eventCount = tick = 0;
    credibility = rules.startCred;
    actionsLeft = ACTIONS;
    landed = resolved = crashes = hijacks = breaches = missingFound = 0;
    gameOver = playerWon = towerDegraded = false;
    failureCause = "";
}

bool GameEngine::loadGameFiles() {
    if (!files.loadAirspace("airspace.txt", graph) || !files.loadFlights("flights.txt", registry, scheduledHead, graph)) return false;
    files.loadCrew("crew.txt", registry);
    eventCount = files.loadScenario("scenario.txt", events, MAX_EVENTS);
    for (Flight* f = registry.getHead(); f != nullptr; f = f->next) {   // starting flights into the trees and queue/heap
        bst.insert(f->callsign, f);
        avl.insert(f->callsign, f);
        setPriority(f, f->priorityLevel);
    }
    return true;
}

void GameEngine::newGame() {
    string name = readLine("Enter CRO name (no spaces - use _ or . instead): ");
    while (name == "" || name.find(' ') != string::npos || name.find('|') != string::npos)
        name = readLine("Name can not be empty or have spaces. Use _ or . (e.g. Afham_Ayub): ");
    resetGame();
    croName = name;
    if (!loadGameFiles()) { cout << "The game can not start without its files." << endl; resetGame(); return; }
    shuffleScenario();
    cout << "Loading scenario... " << registry.getFlightCount() << " flights active. " << rules.maxTicks << " ticks to survive." << endl;
    processEvents();                          // events planned for tick 0
    while (!gameOver) {                       // one loop = one turn = one tick
        actionsLeft = ACTIONS;
        displayState();
        bool turnEnded = false;
        while (!turnEnded && !gameOver) {
            turnEnded = handleChoice(readLine("\nChoice (" + to_string(actionsLeft) + "/2 actions left, 23 = end turn): "));
            if (!turnEnded && !gameOver && actionsLeft <= 0) { cout << "[Both actions used - turn ends]" << endl; turnEnded = true; }
        }
        if (gameOver) break;
        advanceTick();
        if (!gameOver && tick >= rules.maxTicks) endGame(true, "");
    }
    // win / lose box, then the result goes to the leaderboard
    cout << endl;
    border();
    boxLine(playerWon ? "                       YOU WIN" : "                       YOU LOSE");
    border();
    boxLine("CRO:                     " + croName);
    boxLine("Final Credibility:       " + to_string(credibility));
    boxLine("Ticks Used:              " + to_string(tick) + " / " + to_string(rules.maxTicks));
    boxLine("Flights Landed Safely:   " + to_string(landed));
    boxLine("Emergencies Resolved:    " + to_string(resolved));
    boxLine("Crashes / Hijacks / Breaches: " + to_string(crashes) + " / " + to_string(hijacks) + " / " + to_string(breaches));
    boxLine("Missing Found:           " + to_string(missingFound));
    border();
    if (!playerWon) cout << "Failure cause: " << failureCause << endl;
    files.saveResult(croName, playerWon ? "WIN" : "LOSE", credibility, tick, crashes, hijacks, breaches);
    cout << "Result saved to leaderboard." << endl;
    resetGame();
}

void GameEngine::showRules() {
    cout << endl;
    border();
    boxLine("                    MAYDAY-404 RULES");
    border();
    boxLine("Max ticks: " + to_string(rules.maxTicks) + " (1 tick = 30 seconds), 2 actions per turn");
    boxLine("Starting credibility: " + to_string(rules.startCred) + " (max 200)");
    boxLine("Free: 13-16 and 22. 23 ends the turn, 24 counts as LOSE.");
    boxLine("Win:  " + rules.winCondition);
    cout << "|  Lose: " << rules.loseCondition << endl;
    boxLine("GAINS: landing +" + to_string(rules.landingGain) + ", hijack +" + to_string(rules.hijackGain) + ", cyber +"
            + to_string(rules.cyberGain) + ", war +" + to_string(rules.warGain) + ", missing +" + to_string(rules.missingGain));
    boxLine("PENALTIES: wrong -" + to_string(rules.wrongPenalty) + ", failed hijack -" + to_string(rules.hijackFail)
            + ", failed cyber -" + to_string(rules.cyberFail));
    boxLine("  runway 04/17 emergency -" + to_string(rules.runwayPenalty) + ", crash -" + to_string(rules.crashPenalty)
            + ", casualty -" + to_string(rules.casualtyPenalty));
    boxLine("An active cyber alert makes every penalty 5 bigger.");
    boxLine("Only Runway 12 and Runway 09 take emergencies.");
    border();
}

// main menu loop
void GameEngine::run() {
    srand((unsigned)time(0));
    files.loadRules("rules.txt", rules);
    menuCount = files.loadTextLines("gamemenu.txt", menuLines, MAX_LINES);
    if (menuCount == 0) { menuLines[0] = "[01-24] game menu (gamemenu.txt is missing)"; menuCount = 1; }
    while (true) {
        cout << endl;
        border();
        boxLine("               MAYDAY-404 - MAIN MENU");
        border();
        boxLine("[1] New Game");
        boxLine("[2] View Leaderboard");
        boxLine("[3] About");
        boxLine("[4] Rules");
        boxLine("[5] Exit");
        border();
        string choice = readLine("Choice: ");
        if (choice == "1") newGame();
        else if (choice == "2") files.displayLeaderboard();
        else if (choice == "3") {
            string about[MAX_LINES];
            int n = files.loadTextLines("about.txt", about, MAX_LINES);
            for (int i = 0; i < n; i++) cout << about[i] << endl;
        }
        else if (choice == "4") showRules();
        else if (choice == "5") { cout << "Thank you for playing MayDay-404!" << endl; return; }
        else cout << "Invalid choice - enter a number from 1 to 5." << endl;
    }
}

int main() {
    GameEngine game;
    game.run();
    return 0;
}
