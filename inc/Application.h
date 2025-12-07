#ifndef APPLICATION_H
#define APPLICATION_H

#include <bobcat_ui/bobcat_ui.h>
#include <bobcat_ui/button.h>
#include <bobcat_ui/dropdown.h>
#include <bobcat_ui/textbox.h>
#include <bobcat_ui/window.h>
#include <FL/Fl_Scroll.H>

#include <Graph.h>

class Application : public bobcat::Application_ {
    bobcat::Window *window;

    // Main page widgets
    bobcat::Dropdown *start;
    bobcat::Dropdown *dest;
    bobcat::Button *btnCost;
    bobcat::Button *btnTime;
    bobcat::Button *btnStops;

    // Result page widgets
    Fl_Scroll *resultsScroll;
    bobcat::Button *btnBack;

    // Data
    ArrayList<Vertex*> cities;
    Graph g;

    // UI helpers
    void showMainPage();
    void showResultsPage();

    // handlers
    void handleCost(bobcat::Widget *sender);
    void handleTime(bobcat::Widget *sender);
    void handleStops(bobcat::Widget *sender);
    void handleBack(bobcat::Widget *sender);

    // run selected algorithm and display results. algoType: 0=cost,1=time,2=stops
    void runAndDisplay(int algoType);

public:
    Application();
    int run(); // wrapper to call parent run (optional)
};

#endif
