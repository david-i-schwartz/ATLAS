#pragma once
// ofxGui STUB: ofParameter / ofxPanel / ofxButton with the same call shapes as the real addon, no drawing.
#include "ofMain.h"

template <typename T> class ofParameter {
public:
    ofParameter() {}
    ofParameter& set(const std::string& n, T v, T lo, T hi) { name = n; val = v; min = lo; max = hi; return *this; }
    ofParameter& set(const std::string& n, T v) { name = n; val = v; return *this; }
    ofParameter& operator=(const T& v) { val = v; return *this; }
    operator const T&() const { return val; }
    const T& get() const { return val; }
    T getMin() const { return min; } T getMax() const { return max; }
    std::string getName() const { return name; }
    template <typename O> T operator+(const O& o) const { return val + o; }
    template <typename O> T operator-(const O& o) const { return val - o; }
    template <typename O> T operator*(const O& o) const { return val * o; }
    template <typename O> T operator/(const O& o) const { return val / o; }
    template <typename O> ofParameter& operator+=(const O& o) { val += o; return *this; }
    template <typename O> ofParameter& operator-=(const O& o) { val -= o; return *this; }
    template <typename O> bool operator>(const O& o) const { return val > o; }
    template <typename O> bool operator<(const O& o) const { return val < o; }
    template <typename O> bool operator>=(const O& o) const { return val >= o; }
    template <typename O> bool operator<=(const O& o) const { return val <= o; }
private: std::string name; T val{}, min{}, max{};
};
struct ofxBaseGui { virtual ~ofxBaseGui() {} };
class ofxButton : public ofxBaseGui {
public:
    ofxButton* setup(const std::string& n, float = 200, float = 18) { name = n; return this; }
    template <typename C> void addListener(C* obj, void (C::*method)()) { listener = [obj, method]() { (obj->*method)(); }; }
    void trigger() { if (listener) listener(); }
    std::string name; std::function<void()> listener;
};
class ofxPanel {
public:
    void setup(const std::string& = "", const std::string& = "settings.xml", float = 10, float = 10) {}
    void setPosition(float, float) {}
    template <typename T> void add(ofParameter<T>&) {}
    void add(ofxBaseGui*) {}
    void draw() const { ofstub::draw(); }
    void saveToFile(const std::string&) {} void loadFromFile(const std::string&) {}
};
