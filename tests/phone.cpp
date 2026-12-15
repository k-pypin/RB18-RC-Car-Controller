// SPDX-License-Identifier: GPL-3.0-or-later
#include "remote.hpp"
#include <cassert>
#include <cstdio>
using rastar::Remote;
int main() {
    {
        Remote fast;
        using rastar::Band;
        Band band;
        assert(fast.input(1,"ARM 2",0)=="WAIT");
        fast.initialized(true);
        assert(fast.input(1,"GO 1",1)=="DRIVE");
        assert(fast.due(1,true,&band)==1 && band==Band::high);
        assert(fast.input(1,"GO 1",1000)=="DRIVE");
        assert(fast.due(6000,true)<0);
        assert(fast.due(6001,true,&band)==1 && band==Band::low);
        assert(fast.due(26000,true)<0);
        assert(fast.due(26001,true,&band)==1 && band==Band::high);
        assert(fast.input(1,"GO 0",26002)=="READY");
        assert(fast.due(26002,true,&band)==0 && band==Band::low);
        assert(fast.due(32002,true,&band)==0 && band==Band::high);
        assert(fast.input(1,"GO 5",33000)=="DRIVE");
        assert(fast.due(38001,true)<0);
        assert(fast.due(38002,true,&band)==5 && band==Band::low);
        assert(fast.input(1,"STOP",38003)=="SAFE");
        assert(fast.due(38003,true,&band)==0 && band==Band::high);
        assert(fast.due(44003,true,&band)==0 && band==Band::low);
        assert(fast.due(44004,true)<0);
    }
    for (int i=0; i<4; ++i) {
        Remote test;
        const char* commands[] = {"ARM 0","ARM 1","ARM 2","ARM 3"};
        const bool idle = i & 1, dual = i & 2;
        using rastar::Band;
        Band band;
        assert(test.input(2,"ARM 4",0)=="SAFE" && !test.needs_init());
        assert(test.input(2,commands[i],1)=="WAIT");
        test.initialized(true);
        assert(test.due(2,true,&band)==(idle ? 0 : -1));
        assert(test.input(2,"GO 1",3)=="DRIVE");
        assert(test.due(20002,true,&band)==1);
        assert(band==(dual && idle ? Band::low : Band::high));
        assert(test.input(2,"GO 0",21000)=="READY");
        assert(test.due(21000,true,&band)==0);
        assert(test.input(2,"GO 1",22000)=="DRIVE");
        assert(!test.current(0,22001,true));
        assert(test.due(41000,true,&band)==1);
        assert(test.input(2,"STOP",42000)=="SAFE");
        for(int j=0;j<(dual?6:3);++j){
            assert(test.due(42000+j*20000,true,&band)==0);
            assert(band==(dual && (bool(j%2)==idle) ? Band::low : Band::high));
        }
        assert(test.due(162000,true)<0);
        assert(test.input(2,commands[i],170000)=="READY");
        assert(test.due(170001,true)==(idle?0:-1));
        assert(test.due(370000,true)<0);
        assert(test.input(2,commands[i],380000)=="READY");
        assert(test.due(380001,true)==(idle?0:-1));
        assert(test.due(380002,false)<0);
        if(idle) assert(!test.current(0,380003,true));
    }
    puts("PASS: four profiles, quick restart, channel order, idle shutdown");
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
