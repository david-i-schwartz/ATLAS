#pragma once
#include "ofMain.h"
#include "draw.h"
#include <memory>

// A base class. One virtual function is the whole idea: every shape knows how to draw itself,
// so the scene never needs to know which kind it is holding.
struct Shape {
    glm::vec3 pos;
    ofColor color;
    Shape(glm::vec3 p, ofColor c) : pos(p), color(c) {}
    virtual ~Shape() = default;                 // deleting through a Shape* must run the right destructor
    virtual void draw(bool wire) = 0;           // pure virtual: every subclass must provide it
    virtual std::string name() const = 0;
};

struct Box : Shape {
    ofBoxPrimitive prim;
    Box(glm::vec3 p, ofColor c) : Shape(p, c) { prim.set(70); }
    void draw(bool wire) override { prim.setPosition(pos); igme::color(color); if (wire) prim.drawWireframe(); else prim.draw(); }
    std::string name() const override { return "Box"; }
};
struct Sphere : Shape {
    ofSpherePrimitive prim;
    Sphere(glm::vec3 p, ofColor c) : Shape(p, c) { prim.setRadius(40); }
    void draw(bool wire) override { prim.setPosition(pos); igme::color(color); if (wire) prim.drawWireframe(); else prim.draw(); }
    std::string name() const override { return "Sphere"; }
};
struct Ico : Shape {
    ofIcoSpherePrimitive prim;
    Ico(glm::vec3 p, ofColor c) : Shape(p, c) { prim.setRadius(40); prim.setResolution(2); }
    void draw(bool wire) override { prim.setPosition(pos); igme::color(color); if (wire) prim.drawWireframe(); else prim.draw(); }
    std::string name() const override { return "IcoSphere"; }
};
struct Cylinder : Shape {
    ofCylinderPrimitive prim;
    Cylinder(glm::vec3 p, ofColor c) : Shape(p, c) { prim.set(30, 90); }
    void draw(bool wire) override { prim.setPosition(pos); igme::color(color); if (wire) prim.drawWireframe(); else prim.draw(); }
    std::string name() const override { return "Cylinder"; }
};
struct Plane : Shape {
    ofPlanePrimitive prim;
    Plane(glm::vec3 p, ofColor c) : Shape(p, c) { prim.set(90, 90); }
    void draw(bool wire) override { prim.setPosition(pos); igme::color(color); if (wire) prim.drawWireframe(); else prim.draw(); }
    std::string name() const override { return "Plane"; }
};
// The do-now: add Cone here (ofConePrimitive, prim.set(radius, height)) and push one into the scene.

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;

    std::vector<std::unique_ptr<Shape>> scene;  // owning pointers: no delete to forget (Day 6, revisited)
    ofEasyCam cam;
    ofLight light;
    bool wire = false, lit = true;
};
