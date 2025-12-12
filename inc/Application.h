 #ifndef APPLICATION_H

#define APPLICATION_H



#include <bobcat_ui/bobcat_ui.h>

#include <bobcat_ui/window.h>

#include <bobcat_ui/button.h>

#include <bobcat_ui/dropdown.h>

#include <bobcat_ui/group.h>

#include <bobcat_ui/textbox.h>

#include <FL/Fl_Scroll.H>

#include <bobcat_ui/list_box.h>



#include "Graph.h"

#include "ArrayList.h"



struct AlgorithmData {

    int id;

    double value;

    std::string category;

};





struct EdgeRec {

    int from;

    int to;

    int time;

    int price;

    EdgeRec() : from(0), to(0), time(0), price(0) {}

    EdgeRec(int f, int t, int ti, int p) : from(f), to(t), time(ti), price(p) {}

};



class Application : public bobcat::Application_ {

public:

    Application();



private:

    // Window + pages

    bobcat::Window *window;



    bobcat::Group *mainPage;

    bobcat::Group *cheapestPage;

    bobcat::Group *fastestPage;

    bobcat::Group *stopsPage;



    // Main page widgets

    bobcat::Dropdown *start;

    bobcat::Dropdown *dest;

    bobcat::Button *btnCheapest;

    bobcat::Button *btnFastest;

    bobcat::Button *btnStops;



    // Result pages widgets

    bobcat::ListBox *scrollCheapest;

    bobcat::ListBox *scrollFastest;

    bobcat::ListBox *scrollStops;



    bobcat::Button *backCheapest;

    bobcat::Button *backFastest;

    bobcat::Button *backStops;



    // Data

    ArrayList<std::string> names;

    ArrayList<Vertex*> cities_time;

    ArrayList<Vertex*> cities_price;

    Graph g_time;

    Graph g_price;

    ArrayList<EdgeRec> edges;



    // Declaration of the CSV reading utility - CHANGED TO ArrayList

    ArrayList<AlgorithmData> read_csv(const std::string& filename);



    // Init

    void initData();

    void initInterface();



    // Page switching

    void showMain();

    void showCheapest();

    void showFastest();

    void showStops();



    // Handlers (all follow bobcat signature)

    void handleCheapest(bobcat::Widget *sender);

    void handleFastest(bobcat::Widget *sender);

    void handleStops(bobcat::Widget *sender);

    void handleBack(bobcat::Widget *sender);



    // CSV helpers

    ArrayList<std::string> loadVerticesCSV(const std::string &fn);

    ArrayList<EdgeRec> loadEdgesCSV(const std::string &fn);



    // helper to create reversed list of names from Waypoint chain

    ArrayList<std::string> buildPathNames(Waypoint *path);



    // Update the prototypes inside your Application class

    // Optimization: using const & to avoid copying large datasets - CHANGED TO ArrayList

    void algorithm_1(const ArrayList<AlgorithmData>& data);

    void algorithm_2(const ArrayList<AlgorithmData>& data);

    void algorithm_3(const ArrayList<AlgorithmData>& data);



    // New wrapper function to run the sequence

    void run_all_algorithms();

};



#endif