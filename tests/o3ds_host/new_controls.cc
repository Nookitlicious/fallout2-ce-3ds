#include "platform/ctr/ctr_new_controls.h"
#include "platform/ctr/ctr_cursor_speed.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace fallout::ctr_new_controls;
static bool empty(Directions d) { return !(d.up || d.down || d.left || d.right); }
int main() {
    for (bool model : {false, true}) for (bool enabled : {false, true}) for (bool context : {false, true}) {
        assert(shoulderZoom(model, enabled, context) == (model && enabled && context));
        assert(stickPans(model, enabled, context) == (model && enabled && context));
    }
    assert(empty(panDirections(false,false,100,100)));
    assert(empty(panDirections(true,true,100,100)));
    assert(empty(panDirections(true,false,39,-39)));
    auto d = panDirections(true,false,-100,100); assert(d.up && d.left && !d.down && !d.right);
    d = panDirections(true,false,100,-100); assert(d.down && d.right && !d.up && !d.left);
    d = combine({true,false,false,false},{false,true,true,false}); assert(d.up && !d.down && d.left);
    d = combine({false,false,true,false},{false,false,false,true}); assert(d.left && !d.right);
    d = combine({true,false,false,false},{true,false,false,false}); assert(d.up && !d.down);
    assert(std::abs(zoomStep(0.4f,false,true)-0.6f)<0.0001f);
    assert(std::abs(zoomStep(0.4f,true,false)-0.2f)<0.0001f);
    assert(zoomStep(0.9f,false,true)==1.0f);
    assert(zoomStep(0.1f,true,false)==0.0f);
    assert(zoomStep(0.4f,true,true)==0.4f);
    assert(zoomStep(0.4f,false,false)==0.4f);
    namespace speed = fallout::ctr_cursor_speed;
    assert(speed::minimum == 50 && speed::normal == 150 && speed::maximum == 250);
    assert(speed::normalize(150) == 150 && speed::normalize(250) == 250);
    assert(speed::normalize(251) == 250 && speed::normalize(300) == 250);
    assert(speed::scale(0,250)==0 && speed::scale(10,100)==10);
    assert(speed::scale(10,150)==15 && speed::scale(10,250)==25 && speed::scale(-10,250)==-25);
    constexpr int left=32,right=287;
    assert(speed::fromPosition(left,left,right)==50 && speed::fromPosition(right,left,right)==250);
    assert(speed::fromPosition((left+right)/2,left,right)==speed::normal);
    assert(speed::scale(10,speed::normal)==15);
    assert(speed::scale(10,50)==5);
    for(int p=50;p<=250;p+=10) {
        const int x=speed::position(p,left,right);
        assert(speed::fromPosition(x,left,right)==p);
    }
    std::cout << "New controls routing and 50-250% cursor slider checks passed\n";
}
