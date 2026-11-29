#include "platform/ctr/ctr_achievements_state.h"
#include <cassert>
#include <cstdlib>
using namespace fallout::ctr_ach;
int main(int argc,char**argv){
    assert(argc==2);std::string a=std::string(argv[1])+"/a",b=std::string(argv[1])+"/b";
    Ledger l;assert(l.total()==0);assert(!l.observe(-1,99,1));assert(!l.observe(Count,99,1));
    // Real Alpha 1 format with the first 20 IDs and original timestamps.
    FILE* f=fopen(a.c_str(),"wb");assert(f);fprintf(f,"FO2ACH1 20\n");
    for(int i=0;i<LegacyCount;++i)fprintf(f,"%d %d %d\n",i,defs[i].target,1000+i);
    fputs("END\n",f);fclose(f);
    assert(l.read(a));assert(l.total()==20);for(int i=0;i<LegacyCount;++i)assert(l.entries[i].date==1000+i);
    for(int i=LegacyCount;i<Count;++i)assert(!l.unlocked(i));
    assert(!l.completePlatinum(1234));assert(l.entries[Platinum].best==20);
    for(int i=LegacyCount;i<Platinum;++i){assert(!l.observe(i,-10,1));assert(!l.observe(i,defs[i].target-1,1));assert(l.observe(i,defs[i].target,1234+i));assert(!l.observe(i,defs[i].target+100,9000));assert(l.entries[i].date==1234+i);assert(!l.observe(i,0,1));assert(!l.unlocked(Platinum));}
    assert(l.total()==49);assert(l.completePlatinum(9999));assert(l.total()==50);assert(!l.completePlatinum(10000));assert(l.entries[Platinum].date==9999);
    assert(l.write(b));Ledger restored;assert(restored.read(b));assert(restored.total()==50);assert(restored.read(a));assert(restored.total()==50);
    for(int i=0;i<LegacyCount;++i)assert(restored.entries[i].date==1000+i);
    for(int i=LegacyCount;i<Platinum;++i)assert(restored.entries[i].date==1234+i);
    f=fopen(a.c_str(),"wb");assert(f);fputs("FO2ACH1 20\n0 1 100\n",f);fclose(f);Ledger bad;assert(!bad.read(a));assert(bad.total()==0);assert(!restored.read(a));assert(restored.total()==50);
    assert(!l.write(std::string(argv[1])+"/missing/file"));
    Ledger partial;assert(!partial.observe(Rounds,250,1));assert(!partial.completePlatinum(1));assert(partial.write(a));assert(partial.read(b));assert(partial.total()==50);
    std::puts("PASS: 20-ID migration, 29 new thresholds, automatic Platinum, no duplicate unlocks, timestamps, 50-ID persistence, truncated file rejection, monotonic merge, write error");
}
