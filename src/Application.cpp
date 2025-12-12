#include "Application.h"



#include <FL/Enumerations.H>

#include <fstream>

#include <sstream>

#include <iostream>



using namespace std;

using namespace bobcat;



// Temporary struct to hold all path data required for display

struct PathMetrics {

    string path_string;

    int total_time;

    int total_price;

    int total_stops;

};



// ----------------------------------------------------

// Implementation of CSV Reading Utility

// ----------------------------------------------------

ArrayList<AlgorithmData> read_csv(const std::string& filename) {

    ArrayList<AlgorithmData> records;

    std::ifstream file(filename);



    if (!file.is_open()) {

        std::cerr << "Error: Could not open CSV file: " << filename << std::endl;

        return records;

    }



    std::string line;



    while (std::getline(file, line)) {

        std::stringstream ss(line);

        std::string cell;

        AlgorithmData record;



        // 1. ID (int)

        if (std::getline(ss, cell, ',')) {

            try { record.id = std::stoi(cell); }

            catch (...) { std::cerr << "ID parse error. Skipping line." << std::endl; continue; }

        } else { continue; }



        // 2. Value (double)

        if (std::getline(ss, cell, ',')) {

            try { record.value = std::stod(cell); }

            catch (...) { std::cerr << "Value parse error. Skipping line." << std::endl; continue; }

        } else { continue; }



        // 3. Category (string - reads until EOL or next comma)

        if (std::getline(ss, cell)) {

             record.category = cell;

        }



        records.append(record);

    }

    file.close();

    return records;

}



// Implementations of dummy algorithm functions

void Application::algorithm_1(const ArrayList<AlgorithmData>& data) {}

void Application::algorithm_2(const ArrayList<AlgorithmData>& data) {}

void Application::algorithm_3(const ArrayList<AlgorithmData>& data) {}

void Application::run_all_algorithms() {}





///////////////////////////////////////////////////////////////////////////////

// CSV helpers using ArrayList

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

// initData - build graphs (time & price) from CSV files

///////////////////////////////////////////////////////////////////////////////

void Application::initData() {

    // 1. Load Vertices

    names = loadVerticesCSV("/home/me/workspace/assignments/final-project/final-project-ex-1/assests/vertices.csv");

    if (names.size() == 0) {

        names = loadVerticesCSV("/home/me/workspace/assignments/final-project/final-project-ex-1/assests/vertices.csv");

    }



    if (names.size() == 0) {

        cerr << "ERROR: Could not load vertices.csv (or it was empty)." << endl;

        return;

    } else {

        cerr << "Successfully loaded " << names.size() << " cities from CSV." << endl;

    }



    // 2. Create separate Vertex objects for time graph and price graph

    for (int i = 0; i < names.size(); ++i) {

        cities_time.append(new Vertex(names[i]));

        cities_price.append(new Vertex(names[i]));

    }



    // 3. Add vertices to graphs

    for (int i = 0; i < cities_time.size(); ++i) {

        g_time.addVertex(cities_time[i]);

        g_price.addVertex(cities_price[i]);

    }



    // 4. Load Edges

    edges = loadEdgesCSV("/home/me/workspace/assignments/final-project/final-project-ex-1/assests/edges.csv");



    if (edges.size() == 0) {

        cerr << "ERROR: Could not load edges.csv (or it was empty)." << endl;

    } else {

        cerr << "Successfully loaded " << edges.size() << " edges from CSV." << endl;

    }



    // 5. Add edges to time and price graphs (validate indices)

    for (int i = 0; i < edges.size(); ++i) {

        EdgeRec r = edges[i];



        // Bounds check to ensure CSV indices match loaded vertices

        if (r.from < 0 || r.to < 0) continue;

        if (r.from >= cities_time.size() || r.to >= cities_time.size()) {

            cerr << "WARNING: Skipping edge with invalid index: "

                 << r.from << "->" << r.to << endl;

            continue;

        }



        // Add undirected edges to both graphs using appropriate weight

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



    // MAIN PAGE Group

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



    // CHEAPEST PAGE

    cheapestPage = new Group(0, 0, 460, 520);

    backCheapest = new Button(30, 470, 120, 30, "Back");

    ON_CLICK(backCheapest, Application::handleBack);

    scrollCheapest = new ListBox(30, 30, 400, 420, "Cheapest Results");

    scrollCheapest->align(FL_ALIGN_TOP_LEFT);

    scrollCheapest->box(FL_THIN_UP_BOX);

    cheapestPage->hide();

    cheapestPage->end();



    // FASTEST PAGE

    fastestPage = new Group(0, 0, 460, 520);

    backFastest = new Button(30, 470, 120, 30, "Back");

    ON_CLICK(backFastest, Application::handleBack);

    scrollFastest = new ListBox(30, 30, 400, 420, "Fastest Results");

    scrollFastest->align(FL_ALIGN_TOP_LEFT);

    scrollFastest->box(FL_THIN_UP_BOX);

    fastestPage->hide();

    fastestPage->end();



    // LEAST STOPS PAGE

    stopsPage = new Group(0, 0, 460, 520);

    backStops = new Button(30, 470, 120, 30, "Back");

    ON_CLICK(backStops, Application::handleBack);

    scrollStops = new ListBox(30, 30, 400, 420, "Fewest Stops");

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



/**

 * @brief Reverses the Waypoint path into an ordered list of city names.

 * @param path The Waypoint (destination node).

 * @return ArrayList<std::string> of city names (src -> dest).

 */

ArrayList<std::string> Application::buildPathNames(Waypoint *path) {

    ArrayList<std::string> tmp;

    ArrayList<std::string> out;



    Waypoint *t = path;

    while (t != nullptr) {

        tmp.append(t->vertex->data); // path is dest->...->src

        t = t->parent;

    }



    // reverse tmp into out

    for (int i = tmp.size() - 1; i >= 0; --i) {

        out.append(tmp[i]);

        if (i == 0) break;

    }

    return out;

}



/**

 * @brief Calculates all three metrics (Time, Price, Stops) for a given path.

 *

 * This function is necessary because UCS is run on a graph with only ONE weight (Time OR Price),

 * but we need to display both, plus stops. It uses the global 'edges' list to look up the

 * missing metric for each segment.

 * * @param path The final Waypoint (destination node) from a search.

 * @return PathMetrics struct containing formatted string and all totals.

 */

PathMetrics calculateMetrics(Waypoint *path, const ArrayList<EdgeRec>& allEdges, const ArrayList<std::string>& cityNames) {

    PathMetrics metrics = {"", 0, 0, 0};

   

    // 1. Get ordered list of city names

    ArrayList<std::string> namesList;

    ArrayList<int> indices;



    Waypoint *t = path;

    while (t != nullptr) {

        namesList.prepend(t->vertex->data);

        // Find the index of the city name in the global 'names' list

        for (int i = 0; i < cityNames.size(); ++i) {

            if (cityNames[i] == t->vertex->data) {

                indices.prepend(i); // Prepend so indices are (src -> dest) order

                break;

            }

        }

        t = t->parent;

    }



    // 2. Build Path String and Calculate Total Metrics

    metrics.path_string = namesList[0];

    metrics.total_stops = namesList.size() - 2; // Stops = number of connections - 1, or cities - 2



    for (int i = 0; i < namesList.size() - 1; ++i) {

        int fromIdx = indices[i];

        int toIdx = indices[i+1];

       

        // Find the corresponding EdgeRec in the global list for the actual metrics

        int segment_time = 0;

        int segment_price = 0;

        bool found_edge = false;

       

        for (int j = 0; j < allEdges.size(); ++j) {

            // Edges are undirected in the graph, so check both directions in the EdgeRec list

            if ((allEdges[j].from == fromIdx && allEdges[j].to == toIdx) ||

                (allEdges[j].from == toIdx && allEdges[j].to == fromIdx)) {

                segment_time = allEdges[j].time;

                segment_price = allEdges[j].price;

                found_edge = true;

                break;

            }

        }

       

        // If for some reason the edge wasn't found (shouldn't happen with correct data)

        if (!found_edge) {

            cerr << "WARNING: Metrics lookup failed for segment " << namesList[i] << " -> " << namesList[i+1] << endl;

        }



        metrics.total_time += segment_time;

        metrics.total_price += segment_price;

        metrics.path_string += " -> " + namesList[i+1];

    }



    return metrics;

}



void Application::handleCheapest(Widget *sender) {

    int s = start->value();

    int d = dest->value();



    if (s < 0 || d < 0 || s == d) {

        showCheapest();

        if (s == d) scrollCheapest->add("Start and destination must differ.");

        return;

    }



    // Use UCS on the price graph

    Waypoint *path = g_price.ucs(cities_price[s], cities_price[d]);



    showCheapest();



    if (!path) {

        scrollCheapest->add("No path found.");

        return;

    }



    PathMetrics metrics = calculateMetrics(path, edges, names);



    int y = 10;

    // FIX APPLIED HERE

    scrollCheapest->add("Route: " + metrics.path_string);

    y += 35;

   

    // Display all metrics

    scrollCheapest->add("Total Price (Cheapest): $" + to_string(metrics.total_price));

    y += 35;

    scrollCheapest->add("Total Time: " + to_string(metrics.total_time) + " hours");

    y += 35;

    scrollCheapest->add("Total Stops: " + to_string(metrics.total_stops));

}



void Application::handleFastest(Widget *sender) {

    int s = start->value();

    int d = dest->value();



    if (s < 0 || d < 0 || s == d) {

        showFastest();

        if (s == d) scrollFastest->add("Start and destination must differ.");

        return;

    }



    // Use UCS on the time graph

    Waypoint *path = g_time.ucs(cities_time[s], cities_time[d]);



    showFastest();



    if (!path) {

        scrollFastest->add("No path found.");

        return;

    }



    PathMetrics metrics = calculateMetrics(path, edges, names);



    int y = 10;

    // FIX APPLIED HERE

    scrollFastest->add("Route: " + metrics.path_string);

    y += 35;

   

    // Display all metrics

    scrollFastest->add("Total Price: $" + to_string(metrics.total_price));

    y += 35;

    scrollFastest->add("Total Time (Fastest): " + to_string(metrics.total_time) + " hours");

    y += 35;

    scrollFastest->add("Total Stops: " + to_string(metrics.total_stops));

}



void Application::handleStops(Widget *sender) {

    int s = start->value();

    int d = dest->value();



    if (s < 0 || d < 0 || s == d) {

        showStops();

        if (s == d) scrollStops->add("Start and destination must differ.");

        return;

    }



    // Use BFS on the time graph (weight 1 for all edges for path length)

    Waypoint *path = g_time.bfs(cities_time[s], cities_time[d]);



    showStops();



    if (!path) {

        scrollStops->add("No path found.");

        return;

    }



    PathMetrics metrics = calculateMetrics(path, edges, names);



    int y = 10;

    // FIX APPLIED HERE

    scrollStops->add("Route: " + metrics.path_string);

    y += 35;

   

    // Display all metrics

    scrollStops->add("Total Price: $" + to_string(metrics.total_price));

    y += 35;

    scrollStops->add("Total Time: " + to_string(metrics.total_time) + " hours");

    y += 35;

    scrollStops->add("Total Stops (Fewest): " + to_string(metrics.total_stops));

}