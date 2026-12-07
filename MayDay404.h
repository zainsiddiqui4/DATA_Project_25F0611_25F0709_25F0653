/*
=====================================================================
  MayDay-404 - Console Air Traffic Control Game
  CL2001 Data Structures - Semester Project (BCS 3, Fall 2026)
  Every data structure is written by us (no STL containers or algorithms).

  MayDay404.h - SHARED FILE (used by all three members)
  String helpers, game tables, the Flight record and the declaration of
  every class. The code of each class is in its owner's .cpp file:

  MayDay404_Mohsin.cpp   Muhammad Mohsin Hafeez (25F-0709)
      Module 2  EmergencyLanding  circular queue + min-heap
      Module 4  BSTflight         binary search tree
      Module 5  AVLflight         AVL tree
      Module 7  RadarSweep        BFS (queue) and DFS (stack)
      Module 10 tick simulation and scenario events
      Menu options 04-06, 13, 15, 17-19, 22

  MayDay404_Zain.cpp     Zain ul Abideen (25F-0611)
      Module 6  SpaceGraph        adjacency list + adjacency matrix
      Module 8  RouteFinder       Dijkstra with a min-heap
      Module 9  RadarMST          Prim's algorithm with a min-heap
      Module 11 LeaderBoard       reading the .txt files and the leaderboard
      Module 10 landing routes and cyber attacks
      Menu options 07, 08, 11, 16, 20, 21

  MayDay404_Ayesha.cpp   Ayesha Sarwar (25F-0563)
      Module 1  Registration      singly linked list + hash table (linear probing)
      Module 3  CommandHistory    doubly linked list + stack (undo)
      Module 10 GameEngine core   game loop, menus and rules, main()
      Menu options 01-03, 09, 10, 12, 14, 23, 24

  Build: compile the three .cpp files together, for example
    g++ -std=c++11 MayDay404_Mohsin.cpp MayDay404_Zain.cpp MayDay404_Ayesha.cpp -o MayDay404
  Visual Studio: add the three .cpp files to "Source Files" and this
  header to "Header Files" of the same project.
=====================================================================
*/
#ifndef MAYDAY404_H
#define MAYDAY404_H

#define _CRT_SECURE_NO_WARNINGS     // lets Visual Studio use localtime()
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

const int HASH_SIZE = 101;     // prime size of the hash table
const int MAX_SECTORS = 20;    // most sectors + runways in the airspace
const int MAX_FLIGHTS = 100;   // capacity of the landing queue and heap
const int MAX_EVENTS = 100;    // most lines read from scenario.txt
const int MAX_LINES = 60;      // most lines read from gamemenu.txt
const int INF = 1000000;       // "no path yet" distance
const int MAX_CRED = 200;      // credibility can not go higher than this
const int ACTIONS = 2;         // actions per turn

// Table 7: name and escalation window (in ticks) of every priority level (index = level)
const string PRIORITY_NAME[10] = { "", "WAR", "HIJACK", "CYBER", "MISSING", "FUEL", "MEDICAL", "WEATHER", "MECHANICAL", "NORMAL" };
const int WINDOW[10] = { 0, 2, 3, 3, 9, 5, 4, 4, 5, 8 };
// Table 5: threat groups (window = ticks the CRO has before it gets worse)
const string HIJACK_GROUP[3] = { "Dart Jet", "Overflow Jet", "Dangling Jet" };
const string HIJACK_MOTIVE[3] = { "Political", "Criminal", "Unknown" };
const int HIJACK_WINDOW[3] = { 2, 3, 2 };
const string CYBER_GROUP[3] = { "Phantom Root", "Leak Air", "Crack Heap" };
const string CYBER_MOTIVE[3] = { "Radar Tampering", "Communication Jamming", "Control Tower Intrusion" };
const int CYBER_WINDOW[3] = { 2, 3, 1 };
// Table 6: flights that can go missing
const string MISSING_NAME[4] = { "MH370", "PK404", "FT739", "GA542" };
const string MISSING_SECTOR[4] = { "Restricted Zone", "Syntax Sector (West)", "Cache Fly (East)", "Air Segment (North)" };
const int MISSING_WINDOW[4] = { 6, 9, 13, 15 };
const int MISSING_CRED[4] = { 63, 54, 40, 38 };

// ===================== Helper functions (shared) =====================
// "inline" because this header is included by all three .cpp files

// removes spaces and line breaks from both ends of a text
inline string trim(string s) {
    int a = 0, b = (int)s.length() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
    return s.substr(a, b - a + 1);
}

inline string toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] + 32;
    return s;
}

inline string toUpper(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'a' && s[i] <= 'z') s[i] = s[i] - 32;
    return s;
}

inline bool startsWith(string s, string prefix) { return s.substr(0, prefix.length()) == prefix; }

// adds spaces on the right so the text fills "width" characters
inline string pad(string s, int width) {
    while ((int)s.length() < width) s += " ";
    return s;
}

// 5 -> "05"
inline string two(int n) { return (n >= 0 && n < 10 ? "0" : "") + to_string(n); }

// text -> whole number; returns false if the text is not a whole number
inline bool toInt(string s, int& number) {
    s = trim(s);
    if (s == "" || s.length() > 9) return false;
    int start = (s[0] == '-') ? 1 : 0;
    if (start == 1 && s.length() == 1) return false;
    number = 0;
    for (int i = start; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        number = number * 10 + (s[i] - '0');
    }
    if (start == 1) number = -number;
    return true;
}

// splits "a|b|c" into parts and returns how many parts the line really had
inline int splitLine(string line, char separator, string parts[], int maxParts) {
    int count = 0;
    string current = "";
    for (int i = 0; i <= (int)line.length(); i++) {
        if (i == (int)line.length() || line[i] == separator) {
            if (count < maxParts) parts[count] = trim(current);
            count++;
            current = "";
        }
        else current += line[i];
    }
    return count;
}

// callsigns and employee IDs: 2-10 characters, no spaces and no '|'
inline bool isCode(string s) { return s.length() >= 2 && s.length() <= 10 && s.find(' ') == string::npos && s.find('|') == string::npos; }

// 3 (cyber) and 4 (missing) are not aircraft arrivals
inline bool isArrivalPriority(int p) { return p == 1 || p == 2 || (p >= 5 && p <= 9); }

// today as dd-mm-yy
inline string today() {
    time_t now = time(0);
    tm* t = localtime(&now);
    return two(t->tm_mday) + "-" + two(t->tm_mon + 1) + "-" + two(t->tm_year % 100);
}

// "15-11-26" -> 261115 so dates can be compared as numbers
inline int dateValue(string date) {
    string p[3];
    int d, m, y;
    if (splitLine(date, '-', p, 3) != 3 || !toInt(p[0], d) || !toInt(p[1], m) || !toInt(p[2], y)) return 0;
    return y * 10000 + m * 100 + d;
}

// reads one whole line from the keyboard (the program closes if the input ends)
inline string readLine(string prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << endl << "Input ended. Closing MayDay-404." << endl;
        exit(0);
    }
    return trim(line);
}

inline void border() { cout << "+" << string(58, '=') << "+" << endl; }
inline void boxLine(string text) { cout << "|  " << pad(text, 56) << "|" << endl; }

// ===================== Records (shared) =====================

// one aircraft (also a node of the registry linked list)
struct Flight {
    string callsign, aircraftType, airline, origin, destination, currentSector, assignedRunway;
    int passengerCount, fuelRemaining, arrivalTick, priorityLevel;   // fuel is in ticks, 1 = War ... 9 = Normal
    string status;                   // "Holding" (waiting to land) or "Cleared" (flying to its runway)
    int emergencyStart, window;      // tick the current priority started, ticks it may last
    int threatIndex;                 // hijacker group (index in HIJACK_GROUP), -1 if none
    int route[MAX_SECTORS], routeLength, routeStep, ticksToNext;   // Dijkstra route and progress on it
    Flight* next;
    Flight() {
        passengerCount = fuelRemaining = arrivalTick = 0;
        priorityLevel = 9;
        status = "Holding";
        emergencyStart = 0;
        window = 8;
        threatIndex = -1;
        routeLength = routeStep = ticksToNext = 0;
        next = nullptr;
    }
};

// one crew member (node of the crew linked list)
struct CrewMember {
    string employeeID, name, role, assignedCallsign;
    CrewMember* next;
};

// =====================================================================
//  MODULE 1: Aircraft and Crew Registry (linked lists + hash table)
//  Code: MayDay404_Ayesha.cpp
// =====================================================================
class HashTable {
    string keys[HASH_SIZE];
    Flight* values[HASH_SIZE];
    int state[HASH_SIZE];            // 0 = empty, 1 = used, 2 = deleted (tombstone)
    int count, collisions, longestProbe;
    int hashOf(string key);
    int slotOf(string key);
public:
    HashTable();
    void clear();
    bool insert(string key, Flight* flight);
    Flight* find(string key);
    bool remove(string key);
    void displayStats();
};

class Registration {
    Flight* head;
    Flight* tail;
    int flightCount;
    CrewMember* crewHead;
    CrewMember* crewTail;
    HashTable table;                 // callsign -> flight in (almost) one step
public:
    Registration();
    ~Registration();
    void clearAll();
    bool addFlight(Flight* f);
    bool removeFlight(string callsign);
    void updateAllFlights();
    Flight* findFlight(string callsign);
    Flight* getHead();
    int getFlightCount();
    string getPilotName(string callsign);
    void printFlightLine(Flight* f);
    void displayAllFlights();
    bool crewIdExists(string id);
    bool addCrew(CrewMember* c);
    void displayCrew(string callsign);
    void displayAllCrew();
    void displayHashStats();
};

// =====================================================================
//  MODULE 2: Landing & Emergency Dispatch (circular queue + min-heap)
//  Code: MayDay404_Mohsin.cpp
// =====================================================================
class EmergencyLanding {
    Flight* queue[MAX_FLIGHTS];      // circular queue for normal arrivals
    int front, rear, queueCount;
    Flight* heap[MAX_FLIGHTS];       // min-heap for emergencies (most urgent on top)
    int heapCount;
    bool comesFirst(Flight* a, Flight* b);
    void swapItems(int i, int j);
    void heapifyUp(int i);
    void heapifyDown(int i);
public:
    EmergencyLanding();
    void clear();
    bool enqueueNormal(Flight* f);
    Flight* dequeueNormal();
    Flight* frontNormal();
    bool isEmptyNormal();
    void displayNormalQueue();
    bool insertEmergency(Flight* f);
    Flight* extractMin();
    Flight* peekMin();
    bool isEmptyHeap();
    void displayHeap();
    void removeFlight(Flight* f);
};

// =====================================================================
//  MODULE 3: Command History & Undo (doubly linked list + stack)
//  Code: MayDay404_Ayesha.cpp
// =====================================================================
struct CommandNode {
    int tick;
    string action, target;
    CommandNode* prev;
    CommandNode* next;
};

// saved state for undo (node of the linked-list stack)
struct Snapshot {
    int commandNumber;                       // snapshots of one command share a number (furball intercept)
    string action, callsign;                 // CLEAR, REROUTE, ESCALATE, INTERCEPT, COUNTER / flight or sector
    string runway, sector, status;           // prior state of the flight
    int priority, emergencyStart, window;
    int alertGroup, alertWindow, alertStart, alertStage;   // prior cyber alert (COUNTER only)
    string alertCorridor;
    int credGained, resolvedGained;          // points the command gave, taken back by undo
    Snapshot* next;
    Snapshot();
};

class CommandHistory {
    CommandNode* head;
    CommandNode* tail;
    Snapshot* top;                           // top of the undo stack
    int counter;                             // numbers the undoable commands
public:
    CommandHistory();
    ~CommandHistory();
    void clear();
    int newCommandNumber();
    void logCommand(int tick, string action, string target);
    void pushSnapshot(Snapshot* priorState);
    Snapshot* popSnapshot();
    Snapshot* peekSnapshot();
    bool isStackEmpty();
    void displayHistory(int count);
    void displayLastCommand();
};

// =====================================================================
//  MODULES 4 and 5: BST and AVL tree keyed by callsign
//  Code: MayDay404_Mohsin.cpp
// =====================================================================
struct TreeNode {
    string key;
    Flight* flight;
    TreeNode* left;
    TreeNode* right;
    int height;                      // used by the AVL tree
};

// functions shared by both trees
TreeNode* newTreeNode(string key, Flight* f);
int treeHeight(TreeNode* n);
Flight* treeSearch(TreeNode* n, string key);
void treeInorder(TreeNode* n, int& number);
void treeDestroy(TreeNode* n);
TreeNode* minNode(TreeNode* n);

// MODULE 4: Flight Manifest (BST)
class BSTflight {
    TreeNode* root;
    TreeNode* insertNode(TreeNode* n, string key, Flight* f);
    TreeNode* removeNode(TreeNode* n, string key);
public:
    BSTflight();
    ~BSTflight();
    void insert(string key, Flight* f);
    void remove(string key);
    Flight* search(string key);
    void inorderTraversal();         // alphabetical by callsign
    int height();
    void destroyTree();
};

// MODULE 5: Balanced Flight Index (AVL)
class AVLflight {
    TreeNode* root;
    int rotations;
    int h(TreeNode* n);
    void update(TreeNode* n);
    int balance(TreeNode* n);
    TreeNode* rotateRight(TreeNode* y);
    TreeNode* rotateLeft(TreeNode* x);
    TreeNode* rotateLeftRight(TreeNode* n);
    TreeNode* rotateRightLeft(TreeNode* n);
    TreeNode* rebalance(TreeNode* n);
    TreeNode* insertNode(TreeNode* n, string key, Flight* f);
    TreeNode* removeNode(TreeNode* n, string key);
public:
    AVLflight();
    ~AVLflight();
    void insert(string key, Flight* f);
    void remove(string key);
    Flight* search(string key);
    void inorderTraversal();
    int height();                    // stays about log2(n)
    int getRotations();
    void destroyTree();
};

// =====================================================================
//  MODULE 6: Airspace Network (adjacency list + adjacency matrix)
//  Code: MayDay404_Zain.cpp
// =====================================================================
struct AdjNode {
    int to, weight;                  // weight = travel time in ticks (1 tick = 30 seconds)
    AdjNode* next;
};

class SpaceGraph {
    string* names;                   // name of every sector / runway
    AdjNode** adjList;               // one linked list of corridors per sector
    int** matrix;                    // 2D dynamic array: matrix[a][b] = ticks, 0 = no corridor
    int count;
    void append(int from, int to, int weight);
    void unlink(int from, int to);
    bool valid(int i);
public:
    SpaceGraph();
    ~SpaceGraph();
    void clear();
    int findSector(string name);
    int addSector(string name);
    bool addCorridor(int from, int to, int weight);
    bool removeCorridor(int from, int to);
    int getWeight(int from, int to);  // O(1) lookup
    string getName(int i);
    int getSectorCount();
    AdjNode* getNeighbors(int i);
    bool isRunway(int i);
    bool isEmergencyRunway(int i);    // only Runway 12 and Runway 09
    void displayAdjacencyList();
    void displayAdjacencyMatrix();
};

// ---------- small structures used by the graph algorithms ----------

// circular queue of sector numbers (BFS) - Code: MayDay404_Mohsin.cpp
class IntQueue {
    int items[MAX_SECTORS], front, rear, size;
public:
    IntQueue();
    void enqueue(int v);
    int dequeue();
    bool isEmpty();
};

// linked list stack of sector numbers (DFS) - Code: MayDay404_Mohsin.cpp
struct StackNode { int value; StackNode* next; };
class IntStack {
    StackNode* top;
public:
    IntStack();
    ~IntStack();
    void push(int v);
    int pop();
    bool isEmpty();
};

// array min-heap of (distance, sector) pairs for Dijkstra and Prim - Code: MayDay404_Zain.cpp
class DistanceHeap {
    int dist[MAX_SECTORS * MAX_SECTORS], sector[MAX_SECTORS * MAX_SECTORS], size;
    void swapItems(int i, int j);
public:
    DistanceHeap();
    bool isEmpty();
    void insert(int s, int d);
    void extractMin(int& s, int& d);
};

// =====================================================================
//  MODULE 7: Radar Sweep (BFS with a queue, DFS with a stack)
//  Code: MayDay404_Mohsin.cpp
// =====================================================================
class RadarSweep {
    SpaceGraph* graph;
    void bfs(int source, int hops[], int parent[]);
    int dfs(int source, int order[]);
public:
    RadarSweep(SpaceGraph* g);
    int bfsFrom(int source);
    void sectorsWithinHops(int source, int maxHops);
    void dfsFrom(int source);
    bool isReachable(int from, int to);
    bool searchMissingFlight(int lastKnownSector);
};

// =====================================================================
//  MODULE 8: Fastest Intercept Route (Dijkstra)
//  Code: MayDay404_Zain.cpp
// =====================================================================
struct Route {
    int sectors[MAX_SECTORS];
    int count;                       // 0 = no route
    int totalCost;                   // in ticks
};

class RouteFinder {
    SpaceGraph* graph;
public:
    RouteFinder(SpaceGraph* g);
    Route findFastestRoute(int source, int destination);
    void printRoute(Route r);
    int findNearestRunway(int source, bool emergencyOnly);
};

// =====================================================================
//  MODULE 9: Minimum Radar Coverage (Prim's MST)
//  Code: MayDay404_Zain.cpp
// =====================================================================
class RadarMST {
    SpaceGraph* graph;
    int from[MAX_SECTORS], to[MAX_SECTORS], weight[MAX_SECTORS];
    int edges, total, start;
    int reachableWithout(int skipped);
public:
    RadarMST(SpaceGraph* g);
    void computeMST();
    void displayMST();
    void verifyConnectivity();
};

// ===================== Records used by the game engine =====================

// a missing flight lives in its own list (not in the registry, hash table or trees)
struct MissingFlight {
    string name, lastKnownSector;
    int tickWindow, credThreshold, spawnTick;
    MissingFlight* next;
};

// an active cyber attack on one sector
struct CyberAlert {
    string sector, disabledCorridor;
    int group, window, startTick;
    int stage;                       // 0 = active, 1 = corridor disabled, 2 = tower degraded
    CyberAlert* next;
};

struct ScenarioEvent {
    int tick;
    string type, target;
};

// values from rules.txt (constructor = default rules, in MayDay404_Zain.cpp)
struct GameRules {
    int maxTicks, startCred, wrongPenalty, hijackFail, cyberFail, runwayPenalty, crashPenalty, casualtyPenalty;
    int hijackGain, cyberGain, warGain, missingGain, landingGain;
    string winCondition, loseCondition;
    GameRules();
};

// =====================================================================
//  MODULE 11: File Persistence (.txt files and leaderboard)
//  Code: MayDay404_Zain.cpp
// =====================================================================
struct LeaderEntry {
    string cro, result, date;
    int cred, ticks, crash, hijack, breach;
    LeaderEntry* next;
};

class LeaderBoard {
    bool nextLine(ifstream& file, string& line, bool& headerDone, string headerWord);
    void badLine(string file, string line);
    bool ranksHigher(LeaderEntry* a, LeaderEntry* b);
public:
    void loadRules(string filename, GameRules& r);
    int loadTextLines(string filename, string lines[], int maxLines);
    bool loadAirspace(string filename, SpaceGraph& graph);
    bool loadFlights(string filename, Registration& registry, Flight*& scheduledHead, SpaceGraph& graph);
    void loadCrew(string filename, Registration& registry);
    int loadScenario(string filename, ScenarioEvent events[], int maxEvents);
    void saveResult(string cro, string result, int cred, int ticks, int crash, int hijack, int breach);
    void displayLeaderboard();
};

// =====================================================================
//  MODULE 10: Game Loop & UI (ties every module together)
//  Split by feature: each member writes the parts that use their own
//  data structures (see the three groups below).
// =====================================================================
class GameEngine {
    GameRules rules;
    LeaderBoard files;
    string menuLines[MAX_LINES];
    int menuCount;

    Registration registry;
    EmergencyLanding landing;
    CommandHistory history;
    BSTflight bst;
    AVLflight avl;
    SpaceGraph graph;
    RadarSweep radar;
    RouteFinder router;
    RadarMST mst;
    Flight* scheduledHead;           // flights that appear later (Spawn / War events)
    MissingFlight* missingHead;      // missing flights
    CyberAlert* alertHead;           // active cyber alerts
    ScenarioEvent events[MAX_EVENTS];
    int eventCount;

    string croName, failureCause;
    int tick, credibility, actionsLeft;
    int landed, resolved, crashes, hijacks, breaches, missingFound;
    bool gameOver, playerWon, towerDegraded;

    // ----- Ayesha (MayDay404_Ayesha.cpp): game loop, menus, credibility rules, radar display -----
    void endGame(bool won, string cause);
    void penalty(int amount);
    int gain(int amount);
    void wrongCommand(string reason);
    void dispatch(Flight* f);
    void setPriority(Flight* f, int level);
    bool registerFlight(Flight* f);
    void removeEverywhere(Flight* f);
    string pilotOf(Flight* f);
    bool callsignInUse(string cs);
    int randomSector();
    int pendingEmergencies();
    Flight* askFlight();
    int askRunway(string prompt);
    int askSector(string prompt, string defaultName);
    bool askText(string prompt, string& text);
    bool askNumber(string prompt, int low, int high, int& n);
    bool newCallsignOk(string cs);
    Snapshot* snapshotOf(Flight* f, string action, int commandNumber);
    void announce(Flight* f);
    void displayState();
    bool registerAircraft();                 // [01]
    bool registerCrew();                     // [02]
    bool searchFlight();                     // [03]
    int warHandled(Flight* f);
    bool interceptAircraft();                // [09]
    bool escalatePriority();                 // [10]
    bool restore(Snapshot* s);
    bool undo();                             // [12]
    bool handleChoice(string choice);        // also [14], [23], [24]
    void resetGame();
    bool loadGameFiles();
    void newGame();
    void showRules();

    // ----- Mohsin (MayDay404_Mohsin.cpp): tick simulation and scenario events -----
    void moveFlights();
    void landFlight(Flight* f);
    void crash(Flight* f, string reason);
    void emergencyFailed(Flight* f);
    void checkFlights();
    void checkMissing();
    bool isFlightEvent(string type);
    void shuffleScenario();
    bool available(Flight* f);
    Flight* pickTarget(string cs);
    Flight* createArrival(string cs, int priority, int sector);
    void spawnScheduled(string cs, bool war);
    string newCallsign();
    void startFlightEmergency(string target, int level);
    void startMissing(string name);
    void processEvents();
    string clockText();
    void advanceTick();
    void displayMissing();
    bool addTestArrival(bool emergency);     // [04] / [05]
    bool processNextLanding();               // [06]
    void displayPending();                   // [13]
    void displayRecords();                   // [15]
    bool bfsSweep();                         // [17]
    bool dfsTraversal();                     // [18]
    bool searchMissing();                    // [19]
    void compareTrees();                     // [22]

    // ----- Zain (MayDay404_Zain.cpp): landing routes and cyber attacks -----
    bool startApproach(Flight* f, int runway);
    void printVector(Flight* f);
    void checkCyberAlerts();
    void startCyber(string sectorName);
    bool clearFlight();                      // [07]
    bool rerouteFlight();                    // [08]
    bool counterCyber();                     // [11]
    void showAirspace();                     // [16]
    bool fastestRoute();                     // [20]
    bool radarCoverage();                    // [21]

public:
    GameEngine();
    ~GameEngine();
    void run();                              // main menu loop
};

#endif
