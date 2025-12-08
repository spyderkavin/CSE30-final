#include "Application.h"

#include <FL/Enumerations.H>
#include <fstream>
#include <sstream>
#include <iostream>

using namespace std;
using namespace bobcat;


// ----------------------------------------------------
// Data Structure Definition (Consolidated into .cpp)
// ----------------------------------------------------
///struct AlgorithmData {
///    int id;
///    double value;
///    std::string category;
///};

// ----------------------------------------------------
// Implementation of CSV Reading Utility (Optimization: Line-by-Line Read)
// ----------------------------------------------------
std::vector<AlgorithmData> read_csv(const std::string& filename) {
    std::vector<AlgorithmData> records;
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error: Could not open CSV file: " << filename << std::endl;
        return records; 
    }

    std::string line;
    // Optional Optimization: Skip the header row if present.
    // std::getline(file, line); 

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string cell;
        AlgorithmData record;

        // 1. ID (int) - Read and convert
        if (std::getline(ss, cell, ',')) {
            try { record.id = std::stoi(cell); } 
            catch (...) { std::cerr << "ID parse error. Skipping line." << std::endl; continue; }
        } else { continue; }

        // 2. Value (double) - Read and convert
        if (std::getline(ss, cell, ',')) {
            try { record.value = std::stod(cell); } 
            catch (...) { std::cerr << "Value parse error. Skipping line." << std::endl; continue; }
        } else { continue; }

        // 3. Category (string - reads until EOL or next comma)
        if (std::getline(ss, cell)) { 
             record.category = cell; 
        }

        records.push_back(record);
    }
    file.close(); // Optimization: Always close the file stream
    return records;
}






///////////////////////////////////////////////////////////////////////////////
// CSV helpers using ArrayList (no std::vector)
///////////////////////////////////////////////////////////////////////////////
ArrayList<std::string> Application::loadVerticesCSV(const std::string &fn) {
    ArrayList<std::string> out;
    ifstream f(fn.c_str());
    if (!f.is_open()) return out;

    string line;
    while (getline(f, line)) {
        // trim CR
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() == 0) continue;
        out.append(line);
    }
    f.close();
    return out;
}

ArrayList<EdgeRec> Application::loadEdgesCSV(const std::string &fn) {
    ArrayList<EdgeRec> out;
    ifstream f(fn.c_str());
    if (!f.is_open()) return out;

    string line;
    while (getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() == 0) continue;

        stringstream ss(line);
        string a, b, c, d;
        if (!getline(ss, a, ',')) continue;
        if (!getline(ss, b, ',')) continue;
        if (!getline(ss, c, ',')) continue;
        if (!getline(ss, d, ',')) continue;

        try {
            int ia = stoi(a);
            int ib = stoi(b);
            int ic = stoi(c);
            int id = stoi(d);
            out.append(EdgeRec(ia, ib, ic, id));
        } catch (...) {
            // skip malformed line
        }
    }
    f.close();
    return out;
}

///////////////////////////////////////////////////////////////////////////////
// initData - build graphs (time & price). If CSVs not found, fallback to hardcode
///////////////////////////////////////////////////////////////////////////////
void Application::initData() {
    // Try both common filenames (vertices.csv or verticles.csv)
    names = loadVerticesCSV("vertices.csv");
    if (names.size() == 0) names = loadVerticesCSV("verticles.csv");

    if (names.size() == 0) {
        // fallback (professor sample)
        names.append("San Francisco");
        names.append("New York");
        names.append("Rio De Janeiro");
        names.append("Paris");
        names.append("Johannesburg");
        names.append("Moscow");
        names.append("Sydney");
        names.append("Tokyo");
        names.append("Beijing");
    }

    // create separate Vertex objects for time graph and price graph
    for (int i = 0; i < names.size(); ++i) {
        cities_time.append(new Vertex(names[i]));
        cities_price.append(new Vertex(names[i]));
    }

    // add vertices to graphs
    for (int i = 0; i < cities_time.size(); ++i) {
        g_time.addVertex(cities_time[i]);
        g_price.addVertex(cities_price[i]);
    }

    // Load edges.csv (format: fromIndex,toIndex,time,price)
    edges = loadEdgesCSV("edges.csv");
    if (edges.size() == 0) {
        // fallback edges (professor sample)
        edges.append(EdgeRec(0,1,6,450));
        edges.append(EdgeRec(1,2,13,900));
        edges.append(EdgeRec(1,3,7,550));
        edges.append(EdgeRec(1,4,14,1000));
        edges.append(EdgeRec(1,5,15,1100));
        edges.append(EdgeRec(1,6,40,3100));
        edges.append(EdgeRec(2,3,11,750));
        edges.append(EdgeRec(2,8,18,1300));
        edges.append(EdgeRec(3,6,17,1200));
        edges.append(EdgeRec(4,7,16,1180));
        edges.append(EdgeRec(4,6,11,720));
        edges.append(EdgeRec(6,7,10,700));
        edges.append(EdgeRec(6,8,3,250));
        edges.append(EdgeRec(8,5,8,580));
    }

    // Add edges to time and price graphs (validate indices)
    for (int i = 0; i < edges.size(); ++i) {
        EdgeRec r = edges[i];
        if (r.from < 0 || r.to < 0) continue;
        if (r.from >= cities_time.size() || r.to >= cities_time.size()) continue;

        // add undirected edges to both graphs using appropriate weight
        g_time.addEdge(cities_time[r.from], cities_time[r.to], r.time);
        g_price.addEdge(cities_price[r.from], cities_price[r.to], r.price);
    }
}

///////////////////////////////////////////////////////////////////////////////
// Constructor & UI init
///////////////////////////////////////////////////////////////////////////////
Application::Application() {
    initData();
    initInterface();
}

void Application::initInterface() {
    // Window
    window = new Window(100, 100, 460, 520, "Flight Planner (ArrayList-safe)");

    // --------------------------
    // MAIN PAGE Group
    // --------------------------
    mainPage = new Group(0, 0, 460, 520);

    start = new Dropdown(30, 40, 400, 30, "From");
    dest  = new Dropdown(30, 100, 400, 30, "To");

    // populate dropdowns using names
    for (int i = 0; i < names.size(); ++i) {
        start->add(names[i]);
        dest->add(names[i]);
    }

    btnCheapest = new Button(30, 170, 400, 36, "Cheapest Price");
    btnFastest  = new Button(30, 220, 400, 36, "Shortest Time");
    btnStops    = new Button(30, 270, 400, 36, "Least Stops");

    ON_CLICK(btnCheapest, Application::handleCheapest);
    ON_CLICK(btnFastest,  Application::handleFastest);
    ON_CLICK(btnStops,    Application::handleStops);

    mainPage->end();

    // --------------------------
    // CHEAPEST PAGE
    // --------------------------
    cheapestPage = new Group(0, 0, 460, 520);
    backCheapest = new Button(30, 470, 120, 30, "Back");
    ON_CLICK(backCheapest, Application::handleBack);
    scrollCheapest = new Fl_Scroll(30, 30, 400, 420, "Cheapest Results");
    scrollCheapest->align(FL_ALIGN_TOP_LEFT);
    scrollCheapest->box(FL_THIN_UP_BOX);
    cheapestPage->hide();
    cheapestPage->end();

    // --------------------------
    // FASTEST PAGE
    // --------------------------
    fastestPage = new Group(0, 0, 460, 520);
    backFastest = new Button(30, 470, 120, 30, "Back");
    ON_CLICK(backFastest, Application::handleBack);
    scrollFastest = new Fl_Scroll(30, 30, 400, 420, "Fastest Results");
    scrollFastest->align(FL_ALIGN_TOP_LEFT);
    scrollFastest->box(FL_THIN_UP_BOX);
    fastestPage->hide();
    fastestPage->end();

    // --------------------------
    // LEAST STOPS PAGE
    // --------------------------
    stopsPage = new Group(0, 0, 460, 520);
    backStops = new Button(30, 470, 120, 30, "Back");
    ON_CLICK(backStops, Application::handleBack);
    scrollStops = new Fl_Scroll(30, 30, 400, 420, "Fewest Stops");
    scrollStops->align(FL_ALIGN_TOP_LEFT);
    scrollStops->box(FL_THIN_UP_BOX);
    stopsPage->hide();
    stopsPage->end();

    window->show();
}

///////////////////////////////////////////////////////////////////////////////
// Page switching helpers
///////////////////////////////////////////////////////////////////////////////
void Application::showMain() {
    cheapestPage->hide();
    fastestPage->hide();
    stopsPage->hide();
    mainPage->show();
    window->redraw();
}

void Application::showCheapest() {
    mainPage->hide();
    fastestPage->hide();
    stopsPage->hide();
    scrollCheapest->clear();
    cheapestPage->show();
    window->redraw();
}

void Application::showFastest() {
    mainPage->hide();
    cheapestPage->hide();
    stopsPage->hide();
    scrollFastest->clear();
    fastestPage->show();
    window->redraw();
}

void Application::showStops() {
    mainPage->hide();
    cheapestPage->hide();
    fastestPage->hide();
    scrollStops->clear();
    stopsPage->show();
    window->redraw();
}

///////////////////////////////////////////////////////////////////////////////
// Event handlers
///////////////////////////////////////////////////////////////////////////////






void Application::handleBack(Widget *sender) {
    showMain();
}

// helper to build ordered path names (src -> dest)
ArrayList<std::string> Application::buildPathNames(Waypoint *path) {
    ArrayList<std::string> tmp;
    ArrayList<std::string> out;

    Waypoint *t = path;
    while (t != nullptr) {
        tmp.append(t->vertex->data); // path is dest->...->src
        t = t->parent;
    }

    // reverse tmp into out (no std::reverse)
    for (int i = tmp.size() - 1; i >= 0; --i) {
        out.append(tmp[i]);
        if (i == 0) break; // prevent i becoming negative (because i is signed)
    }
    return out;
}

void Application::handleCheapest(Widget *sender) {
    int s = start->value();
    int d = dest->value();

    if (s < 0 || d < 0) {
        showMain();
        return;
    }
    if (s == d) {
        showCheapest();
        scrollCheapest->add(new TextBox(30, 30, 380, 25, "Start and destination must differ."));
        return;
    }

    Waypoint *path = g_price.ucs(cities_price[s], cities_price[d]);

    showCheapest();

    if (!path) {
        scrollCheapest->add(new TextBox(30, 30, 380, 25, "No path found."));
        return;
    }

    ArrayList<std::string> namesList = buildPathNames(path);
    int y = 10;
    for (int i = 0; i < namesList.size(); ++i) {
        scrollCheapest->add(new TextBox(30, y, 380, 25, namesList[i]));
        y += 35;
    }

    int totalPrice = path->partialCost;
    scrollCheapest->add(new TextBox(30, y + 10, 380, 25, string("Total Price: ") + to_string(totalPrice)));
}

void Application::handleFastest(Widget *sender) {
    int s = start->value();
    int d = dest->value();

    if (s < 0 || d < 0) {
        showMain();
        return;
    }
    if (s == d) {
        showFastest();
        scrollFastest->add(new TextBox(30, 30, 380, 25, "Start and destination must differ."));
        return;
    }

    Waypoint *path = g_time.ucs(cities_time[s], cities_time[d]);

    showFastest();

    if (!path) {
        scrollFastest->add(new TextBox(30, 30, 380, 25, "No path found."));
        return;
    }

    ArrayList<std::string> namesList = buildPathNames(path);
    int y = 10;
    for (int i = 0; i < namesList.size(); ++i) {
        scrollFastest->add(new TextBox(30, y, 380, 25, namesList[i]));
        y += 35;
    }

    int totalTime = path->partialCost;
    scrollFastest->add(new TextBox(30, y + 10, 380, 25, string("Total Time: ") + to_string(totalTime)));
}

void Application::handleStops(Widget *sender) {
    int s = start->value();
    int d = dest->value();

    if (s < 0 || d < 0) {
        showMain();
        return;
    }
    if (s == d) {
        showStops();
        scrollStops->add(new TextBox(30, 30, 380, 25, "Start and destination must differ."));
        return;
    }

    Waypoint *path = g_time.bfs(cities_time[s], cities_time[d]);

    showStops();

    if (!path) {
        scrollStops->add(new TextBox(30, 30, 380, 25, "No path found."));
        return;
    }

    ArrayList<std::string> namesList = buildPathNames(path);
    int y = 10;
    for (int i = 0; i < namesList.size(); ++i) {
        scrollStops->add(new TextBox(30, y, 380, 25, namesList[i]));
        y += 35;
    }

    int stops = namesList.size() - 1;
    scrollStops->add(new TextBox(30, y + 10, 380, 25, string("Stops: ") + to_string(stops)));
}
