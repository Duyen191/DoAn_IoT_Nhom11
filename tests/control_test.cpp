#include "../wokwi/control.h"
#include <cassert>
#include <iostream>
int main(){struct Row{float t;bool valid,hot,boost;int pwm;bool alarm,fault;}; Row rows[]={ {30,1,0,0,0,0,0},{35,1,0,0,30,0,0},{45,1,0,0,60,0,0},{55,1,0,0,85,0,0},{65,1,0,0,100,0,0},{70,1,0,0,100,1,0},{68,1,1,0,100,1,0},{65,1,1,0,100,0,0},{30,1,0,1,100,0,0},{30,0,0,0,100,0,1},{70,1,0,1,100,1,0},{34.9,1,0,0,0,0,0},{44.9,1,0,0,30,0,0},{54.9,1,0,0,60,0,0},{64.9,1,0,0,85,0,0}}; int n=0;for(auto r:rows){auto v=decide(r.t,r.valid,r.hot,r.boost);assert(v.pwm==r.pwm&&v.hot==r.alarm&&v.fault==r.fault);std::cout<<"T"<<++n<<" PASS: "<<r.t<<" C -> PWM "<<v.pwm<<"%, hot="<<v.hot<<", fault="<<v.fault<<"\n";} }
