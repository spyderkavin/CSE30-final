// Application.cpp - fixed version
#include "Application.h"

#include <FL/Enumerations.H>
#include <FL/Fl_Scroll.H>
#include <bobcat_ui/bobcat_ui.h>
#include <bobcat_ui/button.h>
#include <bobcat_ui/dropdown.h>
#include <bobcat_ui/textbox.h>
#include <bobcat_ui/window.h>

#include <iostream>
#include <string>

using namespace bobcat;
using namespace std;

Application::Application() {
    // Paths (adjust if your assets are elsewhere)
    const string vertsPath = "./assets/vertices.csv";
    const string edgesPath = "./assets/edges.csv";

    // Try load CSVs first (important)
    bool okV = g.loadVerticesCSV(vertsPath);
    bool okE = false;
    if (okV) {
        okE = g.loadEdgesCSV(edgesPath);
    }

    cerr << "[DEBUG] loadVerticesCSV(" << vertsPath << ") -> " << okV << endl;
    cerr << "[DEBUG] loadEdgesCSV(" << edgesPath << ") -> " << okE << endl;
    cerr << "[DEBUG] Graph vertices count: " << g.vertices.size() << endl;

    // copy vertices into local dropdown list reference (cities) AFTER loading
    for (int i = 0; i < g.vertices.size(); i++) {
        cities.append(g.vertices[i]);
        cerr << "[DEBUG] vertex[" << i << "]: " << g.vertices[i]->data << endl;
    }

    ///////////////////////////
    // Build the interface
    ///////////////////////////
    window = new Window(100, 100, 420, 470, "Flight Planner");

    // Main page widgets
    start = new Dropdown(20, 40, 380, 25, "Starting Point");
    dest  = new Dropdown(20, 90, 380, 25, "Destination");

    // populate dropdowns safely
    if (cities.size() == 0) {
        // Add placeholders so dropdown doesn't crash if empty
        start->add("NO VERTICES");
        dest->add("NO VERTICES");
    } else {
        for (int i = 0; i < cities.size(); i++) {
            start->add(cities[i]->data);
            dest->add(cities[i]->data);
        }
        // Ensure a default selection is set (FLTK dropdowns usually default to index 0)
        start->value(0);
        dest->value(0);
    }

    btnCost = new Button(20, 140, 180, 30, "Cheapest (Cost)");
    btnTime = new Button(220, 140, 180, 30, "Shortest (Time)");
    btnStops= new Button(20, 190, 380, 30, "Least Stops");

    ON_CLICK(btnCost, Application::handleCost);
    ON_CLICK(btnTime, Application::handleTime);
    ON_CLICK(btnStops, Application::handleStops);

    // Results page (initially hidden)
    resultsScroll = new Fl_Scroll(20, 240, 380, 190, "Results");
    resultsScroll->align(FL_ALIGN_TOP_LEFT);
    resultsScroll->box(FL_THIN_UP_BOX);
    resultsScroll->hide();

    btnBack = new Button(20, 440, 380, 25, "Back");
    ON_CLICK(btnBack, Application::handleBack);
    btnBack->hide();

    window->show();
}

int Application::run() {
    return bobcat::Application_::run();
}

void Application::showMainPage() {
    start->show();
    dest->show();
    btnCost->show();
    btnTime->show();
    btnStops->show();

    resultsScroll->hide();
    btnBack->hide();
    window->redraw();
}

void Application::showResultsPage() {
    start->hide();
    dest->hide();
    btnCost->hide();
    btnTime->hide();
    btnStops->hide();

    resultsScroll->show();
    btnBack->show();
    window->redraw();
}

void Application::handleBack(bobcat::Widget *sender) {
    resultsScroll->clear();
    showMainPage();
}

// three handlers just call runAndDisplay with appropriate code
void Application::handleCost(bobcat::Widget *sender) {
    runAndDisplay(0);
}
void Application::handleTime(bobcat::Widget *sender) {
    runAndDisplay(1);
}
void Application::handleStops(bobcat::Widget *sender) {
    runAndDisplay(2);
}

void Application::runAndDisplay(int algoType) {
    resultsScroll->clear();
    window->redraw();

    // ensure dropdown indices are valid
    int startIndex = start->value();
    int destIndex  = dest->value();

    // Defensive checks and friendly messages
    if (cities.size() == 0) {
        resultsScroll->add(new TextBox(10, 10, 360, 25, "Error: No vertices loaded (check CSV path)."));
        showResultsPage();
        return;
    }

    // value() semantics: some dropdown implementations return -1 if nothing selected
    if (startIndex < 0 || destIndex < 0 || startIndex >= cities.size() || destIndex >= cities.size()) {
        // Try to recover by using the first available entries (if present)
        if (cities.size() > 0) {
            startIndex = std::max(0, std::min(startIndex, cities.size()-1));
            destIndex  = std::max(0, std::min(destIndex,  cities.size()-1));
        } else {
            resultsScroll->add(new TextBox(10, 10, 360, 25, "Error: invalid start/destination selection."));
            showResultsPage();
            return;
        }
    }

    Vertex *s = cities[startIndex];
    Vertex *d = cities[destIndex];

    // Extra guard
    if (!s || !d) {
        resultsScroll->add(new TextBox(10, 10, 360, 25, "Error: invalid vertex pointers (null)."));
        showResultsPage();
        return;
    }

    Waypoint *path = nullptr;
    try {
        if (algoType == 0) {
            path = g.dijkstraCost(s, d);
        } else if (algoType == 1) {
            path = g.dijkstraTime(s, d);
        } else {
            path = g.bfsStops(s, d);
        }
    } catch (const std::exception &ex) {
        resultsScroll->add(new TextBox(10, 10, 360, 25, string("Exception during search: ") + ex.what()));
        showResultsPage();
        return;
    }

    if (!path) {
        resultsScroll->add(new TextBox(10, 10, 360, 25, "No path found."));
        showResultsPage();
        return;
    }

    // compute totals walking back parents
    int totalCost = 0;
    int totalTime = 0;
    int stops = 0;
    Waypoint *tmp = path;
    while (tmp != nullptr) {
        if (tmp->parent != nullptr) {
            totalCost += tmp->lastCost;
            totalTime += tmp->lastTime;
            stops++;
        }
        tmp = tmp->parent;
    }

    // reconstruct ordered array of vertices
    ArrayList<Vertex*> ordered = g.reconstructPath(path);

    // display itinerary
    int y = resultsScroll->y() + 10;
    resultsScroll->add(new TextBox(10, y, 360, 25, "Itinerary:"));
    y += 35;

    for (int i = 0; i < ordered.size(); i++) {
        string line = to_string(i) + ": " + ordered[i]->data;
        resultsScroll->add(new TextBox(20, y, 340, 25, line));
        y += 30;
    }

    // display totals
    string totals = "Total Cost: $" + to_string(totalCost) + "   Total Time: " + to_string(totalTime) + "   Stops: " + to_string(stops);
    resultsScroll->add(new TextBox(10, y, 360, 25, totals));
    y += 30;

    showResultsPage();
    window->redraw();
}
