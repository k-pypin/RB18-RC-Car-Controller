// SPDX-License-Identifier: GPL-3.0-or-later
#include "remote.hpp"
#include <cassert>
#include <cstdio>
using rastar::Remote;
int main() {
    Remote r;
    assert(r.input(1,"STATUS",0) == "SAFE" && !r.needs_init());
    assert(r.input(1,"GO 1",1) == "SAFE");
    assert(r.input(1,"ARM",2) == "WAIT" && r.needs_init());
    assert(r.input(1,"GO 0",3) == "WAIT");
    r.initialized(true);
    assert(r.input(1,"GO 0",4) == "READY" && r.due(5,true) < 0);
    assert(r.input(1,"GO 5",6) == "DRIVE" && r.due(6,true)==5);
    assert(r.input(2,"ARM",8) == "BUSY");
    assert(r.input(2,"GO 2",9) == "BUSY");
    assert(r.input(1,"GO 1",10) == "DRIVE" && !r.current(5,11,true));
    assert(r.due(20006,true)==1);
    assert(r.input(1,"GO 0",21000) == "READY");
    assert(r.due(21000,true)==0 && r.due(41000,true)==0 && r.due(61000,true)==0);
    assert(r.due(81000,true)<0);
    assert(r.input(1,"GO 10",85000)=="DRIVE");
    assert(r.due(85000,true)==10);
    assert(r.due(285000,true)==0 && r.input(1,"GO 10",285001)=="SAFE");
    assert(r.input(1,"ARM",285002)=="READY");
    assert(r.input(1,"GO 9",285003)=="DRIVE");
    assert(r.due(305000,false)==0 && !r.current(9,305001,false));
    assert(r.input(1,"ARM",310000)=="READY");
    assert(r.input(1,"GO 2",310001)=="DRIVE");
    r.disconnect(1);
    assert(r.input(1,"GO 2",310002)=="SAFE");
    assert(r.input(2,"ARM",320000)=="READY");
    assert(r.input(2,"GO 3",320001)=="SAFE");
    assert(r.input(2,"ARM",330000)=="READY");
    assert(r.input(2,"GO 1",330001)=="DRIVE");
    assert(r.input(2,"STOP",330002)=="SAFE" && r.due(330002,true)==0);
    r.fault();
    assert(r.input(1,"ARM",340000)=="FAULT" && r.due(400000,true)<0);
    puts("PASS: USB phone lease, neutral, ownership, timeout, stale GO, STOP, fault");
}
